#pragma once

#include "json.hpp"

#include <string>
#include <optional>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <ctime>

namespace cfg {

using ChangeCallback = std::function<void()>;

class ConfigManager {
public:
    explicit ConfigManager(const std::string& filepath,
                           std::chrono::seconds watchInterval = std::chrono::seconds(0));
    ~ConfigManager();

    ConfigManager(const ConfigManager&)            = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    void onReload(ChangeCallback cb);

    std::optional<std::string> getString(const std::string& key) const;
    std::optional<int>         getInt   (const std::string& key) const;
    std::optional<bool>        getBool  (const std::string& key) const;
    std::optional<double>      getDouble(const std::string& key) const;

    std::string getString(const std::string& key, const std::string& defaultVal) const;
    int         getInt   (const std::string& key, int                defaultVal) const;
    bool        getBool  (const std::string& key, bool               defaultVal) const;
    double      getDouble(const std::string& key, double             defaultVal) const;

    void reload();
    void dump() const;

private:
    void        loadFromFile();
    void        watchLoop();
    std::time_t lastModifiedTime() const;

    std::string               filepath_;
    std::chrono::seconds      watchInterval_;
    nlohmann::json            data_;
    mutable std::mutex        mutex_;
    std::thread               watcher_;
    std::atomic<bool>         running_{ false };
    ChangeCallback            callback_;
    std::time_t               lastMtime_{ 0 };
};

} // namespace cfg
