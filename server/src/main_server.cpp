#include "game_launcher.hpp"

#include <httplib.h>
#include <nlohmann/json.hpp>
#include <windows.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>

using json = nlohmann::json;

namespace {
bool authorized(const httplib::Request& request, httplib::Response& response, const std::string& token) {
    const std::string supplied = request.get_header_value("Authorization");
    const std::string expected = "Bearer " + token;
    unsigned char difference = static_cast<unsigned char>(supplied.size() ^ expected.size());
    const auto length = (std::min)(supplied.size(), expected.size());
    for (size_t i = 0; i < length; ++i) difference |= static_cast<unsigned char>(supplied[i] ^ expected[i]);
    if (difference == 0 && supplied.size() == expected.size()) return true;
    response.status = 401;
    response.set_content(R"({"error":"unauthorized"})", "application/json");
    return false;
}

std::string get_token() {
    std::array<char, 512> value{};
    const DWORD size = GetEnvironmentVariableA("LITECLOUD_TOKEN", value.data(), static_cast<DWORD>(value.size()));
    if (size == 0 || size >= value.size()) return {};
    return std::string(value.data(), size);
}

bool send_key(WORD key, bool pressed) {
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = key;
    input.ki.dwFlags = pressed ? 0 : KEYEVENTF_KEYUP;
    return SendInput(1, &input, sizeof(input)) == 1;
}
}

int main(int argc, char** argv) {
    std::filesystem::path games_root = L"C:\\Games";
    std::filesystem::path client_root = L"client";
    std::string host = "127.0.0.1";
    int port = 8080;
    bool lan_requested = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--games-root" && i + 1 < argc) games_root = std::filesystem::u8path(argv[++i]);
        else if (arg == "--client-root" && i + 1 < argc) client_root = std::filesystem::u8path(argv[++i]);
        else if (arg == "--port" && i + 1 < argc) port = std::stoi(argv[++i]);
        else if (arg == "--listen-lan") lan_requested = true;
        else {
            std::cerr << "Usage: litecloud-server [--games-root PATH] [--client-root PATH] [--port PORT] [--listen-lan]\n";
            return 2;
        }
    }
    if (port < 1 || port > 65535) {
        std::cerr << "Port must be between 1 and 65535\n";
        return 2;
    }
    const auto token = get_token();
    if (token.size() < 32) {
        std::cerr << "Set LITECLOUD_TOKEN to a secret of at least 32 characters.\n";
        return 2;
    }

    try {
        GameLauncher launcher(games_root);
        httplib::Server server;
        if (!server.set_mount_point("/", client_root.string())) {
            std::cerr << "Client directory not found: " << client_root.string() << '\n';
            return 2;
        }
        server.set_read_timeout(5, 0);
        server.set_write_timeout(5, 0);
        server.set_payload_max_length(16 * 1024);
        std::mutex input_mutex;
        std::unordered_set<std::string> held;
        const std::unordered_map<std::string, WORD> keys{
            {"a", VK_SPACE}, {"b", VK_ESCAPE}, {"x", 'E'}, {"y", 'Q'},
            {"up", VK_UP}, {"down", VK_DOWN}, {"left", VK_LEFT}, {"right", VK_RIGHT},
            {"start", VK_RETURN}, {"back", VK_BACK}, {"l1", 'C'}, {"r1", 'V'},
            {"w", 'W'}, {"a_key", 'A'}, {"s", 'S'}, {"d", 'D'}
        };

        server.Get("/api/games", [&](const auto& request, auto& response) {
            if (!authorized(request, response, token)) return;
            json result = json::array();
            for (const auto& game : launcher.list()) result.push_back({{"id", game.id}, {"name", game.name}, {"running", game.running}});
            response.set_content(json{{"games", result}}.dump(), "application/json");
        });
        server.Post(R"(/api/games/([a-f0-9]{8})/start)", [&](const auto& request, auto& response) {
            if (!authorized(request, response, token)) return;
            std::string error;
            if (!launcher.start(request.matches[1], error)) {
                response.status = 400;
                response.set_content(json{{"error", error}}.dump(), "application/json");
                return;
            }
            response.set_content(R"({"ok":true})", "application/json");
        });
        server.Post(R"(/api/games/([a-f0-9]{8})/stop)", [&](const auto& request, auto& response) {
            if (!authorized(request, response, token)) return;
            std::string error;
            if (!launcher.stop(request.matches[1], error)) {
                response.status = 400;
                response.set_content(json{{"error", error}}.dump(), "application/json");
                return;
            }
            response.set_content(R"({"ok":true})", "application/json");
        });
        server.Post("/api/input", [&](const auto& request, auto& response) {
            if (!authorized(request, response, token)) return;
            try {
                const auto body = json::parse(request.body);
                const auto action = body.at("action").get<std::string>();
                const bool pressed = body.value("pressed", false);
                std::lock_guard lock(input_mutex);
                if (action == "release_all") {
                    bool ok = true;
                    for (const auto& held_action : held) ok = send_key(keys.at(held_action), false) && ok;
                    held.clear();
                    if (!ok) {
                        response.status = 500;
                        response.set_content(R"({"error":"input release failed"})", "application/json");
                        return;
                    }
                } else {
                    const auto key = keys.find(action);
                    if (key == keys.end()) {
                        response.status = 400;
                        response.set_content(R"({"error":"unsupported action"})", "application/json");
                        return;
                    }
                    if (pressed) {
                        if (held.insert(action).second && !send_key(key->second, true)) {
                            held.erase(action);
                            response.status = 500;
                            response.set_content(R"({"error":"input injection failed"})", "application/json");
                            return;
                        }
                    } else if (held.erase(action) > 0 && !send_key(key->second, false)) {
                        response.status = 500;
                        response.set_content(R"({"error":"input release failed"})", "application/json");
                        return;
                    }
                }
                response.set_content(R"({"ok":true})", "application/json");
            } catch (const json::exception&) {
                response.status = 400;
                response.set_content(R"({"error":"invalid JSON request"})", "application/json");
            }
        });
        server.Get("/api/status", [&](const auto& request, auto& response) {
            if (!authorized(request, response, token)) return;
            response.set_content(R"({"streaming":"not_implemented","input":"keyboard"})", "application/json");
        });

        host = lan_requested ? "0.0.0.0" : host;
        std::cout << "LiteCloud host listening on " << host << ':' << port << " (video streaming is not implemented).\n";
        std::cout << "LAN mode is plain HTTP; use only behind a trusted VPN or TLS proxy.\n";
        if (!server.listen(host, port)) {
            std::cerr << "Could not bind listener. Check port availability and firewall policy.\n";
            return 1;
        }
    } catch (const std::exception& exception) {
        std::cerr << "Startup failed: " << exception.what() << '\n';
        return 1;
    }
    return 0;
}
