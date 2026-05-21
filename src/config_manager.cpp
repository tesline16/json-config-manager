#include "config_manager.h"

#include <fstream>
#include <iostream>
#include <sys/stat.h>

namespace cfg {

ConfigManager::ConfigManager(const std::string& filepath,
                             std::chrono::seconds watchInterval)
    : filepath_(filepath)
    , watchInterval_(watchInterval)
{
    loadFromFile();

    if (watchInterval_.count() > 0) {
        running_ = true;
        watcher_ = std::thread(&ConfigManager::watchLoop, this);
    }
}

ConfigManager::~ConfigManager() {
    running_ = false;
    if (watcher_.joinable()) {
        watcher_.join();
    }
}

void ConfigManager::onReload(ChangeCallback cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    callback_ = std::move(cb);
}

void ConfigManager::reload() {
    loadFromFile();
}

void ConfigManager::dump() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::cout << data_.dump(4) << "\n";
}

std::optional<std::string> ConfigManager::getString(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (data_.contains(key) && data_[key].is_string())
        return data_[key].get<std::string>();
    return std::nullopt;
}

std::optional<int> ConfigManager::getInt(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (data_.contains(key) && data_[key].is_number_integer())
        return data_[key].get<int>();
    return std::nullopt;
}

std::optional<bool> ConfigManager::getBool(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (data_.contains(key) && data_[key].is_boolean())
        return data_[key].get<bool>();
    return std::nullopt;
}

std::optional<double> ConfigManager::getDouble(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (data_.contains(key) && data_[key].is_number())
        return data_[key].get<double>();
    return std::nullopt;
}

std::string ConfigManager::getString(const std::string& key, const std::string& def) const {
    return getString(key).value_or(def);
}

int ConfigManager::getInt(const std::string& key, int def) const {
    return getInt(key).value_or(def);
}

bool ConfigManager::getBool(const std::string& key, bool def) const {
    return getBool(key).value_or(def);
}

double ConfigManager::getDouble(const std::string& key, double def) const {
    return getDouble(key).value_or(def);
}

void ConfigManager::loadFromFile() {
    std::ifstream file(filepath_);
    if (!file.is_open())
        throw std::runtime_error("ConfigManager: cannot open file: " + filepath_);

    nlohmann::json parsed;
    try {
        file >> parsed;
    } catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error("ConfigManager: JSON parse error: " + std::string(e.what()));
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        data_      = std::move(parsed);
        lastMtime_ = lastModifiedTime();
    }
}

void ConfigManager::watchLoop() {
    while (running_.load()) {
        std::this_thread::sleep_for(watchInterval_);
        std::time_t mtime = lastModifiedTime();
        if (mtime != lastMtime_) {
            try {
                loadFromFile();
                std::cout << "[ConfigManager] Reloaded: " << filepath_ << "\n";
                ChangeCallback cb;
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    cb = callback_;
                }
                if (cb) cb();
            } catch (const std::exception& e) {
                std::cerr << "[ConfigManager] Reload failed: " << e.what() << "\n";
            }
        }
    }
}

std::time_t ConfigManager::lastModifiedTime() const {
    struct stat st{};
    if (::stat(filepath_.c_str(), &st) == 0)
        return st.st_mtime;
    return 0;
}

} // namespace cfg
