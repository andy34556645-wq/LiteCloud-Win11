#pragma once

#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

struct GameInfo {
    std::string id;
    std::string name;
    bool running{};
};

class GameLauncher {
public:
    explicit GameLauncher(std::filesystem::path games_root);
    std::vector<GameInfo> list();
    bool start(const std::string& id, std::string& error);
    bool stop(const std::string& id, std::string& error);

private:
    struct GameEntry {
        std::string id;
        std::filesystem::path path;
    };

    std::vector<GameEntry> scan() const;
    static std::string make_id(const std::filesystem::path& relative_path);
    bool is_running_locked(const std::string& id) const;

    std::filesystem::path root_;
    mutable std::mutex mutex_;
    std::unordered_map<std::string, void*> processes_;
};
