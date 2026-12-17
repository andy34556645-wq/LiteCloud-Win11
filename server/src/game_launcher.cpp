#include "game_launcher.hpp"

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <windows.h>

namespace {
std::wstring lower(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) { return static_cast<wchar_t>(towlower(ch)); });
    return value;
}

bool is_within(const std::filesystem::path& root, const std::filesystem::path& candidate) {
    const auto root_text = lower(root.native());
    const auto candidate_text = lower(candidate.native());
    return candidate_text.size() > root_text.size() &&
           candidate_text.compare(0, root_text.size(), root_text) == 0 &&
           (root_text.back() == L'\\' || candidate_text[root_text.size()] == L'\\');
}
}

GameLauncher::GameLauncher(std::filesystem::path games_root) {
    std::error_code ec;
    root_ = std::filesystem::canonical(std::move(games_root), ec);
    if (ec || !std::filesystem::is_directory(root_)) {
        throw std::runtime_error("Games root must be an existing directory");
    }
}

std::string GameLauncher::make_id(const std::filesystem::path& relative_path) {
    uint32_t hash = 2166136261u;
    const auto text = relative_path.generic_string();
    for (const unsigned char ch : text) {
        hash = (hash ^ ch) * 16777619u;
    }
    std::ostringstream result;
    result << std::hex << std::setfill('0') << std::setw(8) << hash;
    return result.str();
}

std::vector<GameLauncher::GameEntry> GameLauncher::scan() const {
    std::vector<GameEntry> entries;
    std::error_code ec;
    for (std::filesystem::recursive_directory_iterator it(root_, std::filesystem::directory_options::skip_permission_denied, ec), end;
         it != end; it.increment(ec)) {
        if (ec) {
            ec.clear();
            continue;
        }
        if (it->is_symlink(ec)) {
            if (it->is_directory(ec)) it.disable_recursion_pending();
            continue;
        }
        if (!it->is_regular_file(ec) || lower(it->path().extension().native()) != L".exe") continue;
        const auto canonical_path = std::filesystem::canonical(it->path(), ec);
        if (ec || !is_within(root_, canonical_path)) {
            ec.clear();
            continue;
        }
        entries.push_back({make_id(std::filesystem::relative(canonical_path, root_, ec)), canonical_path});
        ec.clear();
    }
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.path < b.path; });
    return entries;
}

bool GameLauncher::is_running_locked(const std::string& id) {
    const auto found = processes_.find(id);
    if (found == processes_.end()) return false;
    const auto process = static_cast<HANDLE>(found->second);
    if (WaitForSingleObject(process, 0) == WAIT_TIMEOUT) return true;
    CloseHandle(process);
    processes_.erase(found);
    return false;
}

std::vector<GameInfo> GameLauncher::list() {
    const auto entries = scan();
    std::vector<GameInfo> result;
    std::lock_guard lock(mutex_);
    result.reserve(entries.size());
    for (const auto& entry : entries) {
        result.push_back({entry.id, entry.path.stem().string(), is_running_locked(entry.id)});
    }
    return result;
}

bool GameLauncher::start(const std::string& id, std::string& error) {
    const auto entries = scan();
    const auto found = std::find_if(entries.begin(), entries.end(), [&](const auto& item) { return item.id == id; });
    if (found == entries.end()) {
        error = "Game not found under the configured games root";
        return false;
    }

    std::lock_guard lock(mutex_);
    if (is_running_locked(id)) {
        error = "Game is already running";
        return false;
    }

    std::wstring command_line = L"\"" + found->path.native() + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(found->path.c_str(), command_line.data(), nullptr, nullptr, FALSE,
                        CREATE_NEW_PROCESS_GROUP, nullptr, found->path.parent_path().c_str(), &startup, &process)) {
        error = "CreateProcessW failed with Windows error " + std::to_string(GetLastError());
        return false;
    }
    CloseHandle(process.hThread);
    processes_[id] = process.hProcess;
    return true;
}

bool GameLauncher::stop(const std::string& id, std::string& error) {
    std::lock_guard lock(mutex_);
    if (!is_running_locked(id)) {
        error = "Game is not running under this service";
        return false;
    }
    const auto process = static_cast<HANDLE>(processes_.at(id));
    if (!TerminateProcess(process, 0)) {
        error = "TerminateProcess failed with Windows error " + std::to_string(GetLastError());
        return false;
    }
    WaitForSingleObject(process, 5000);
    CloseHandle(process);
    processes_.erase(id);
    return true;
}
