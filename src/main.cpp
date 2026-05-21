#include "config_manager.h"
#include <iostream>
#include <thread>
#include <chrono>

int main() {
    std::cout << "=== Basic load ===\n";
    cfg::ConfigManager config("config/settings.json");

    std::string appName = config.getString("app_name", "unknown");
    std::cout << "app_name   : " << appName << "\n";

    if (auto port = config.getInt("port"))
        std::cout << "port       : " << *port << "\n";

    bool debug = config.getBool("debug_mode", false);
    std::cout << "debug_mode : " << std::boolalpha << debug << "\n";

    double timeout = config.getDouble("timeout_seconds", 30.0);
    std::cout << "timeout    : " << timeout << "s\n";

    std::cout << "\n=== Full config dump ===\n";
    config.dump();

    std::cout << "\n=== Live reload (watching 4s) ===\n";
    cfg::ConfigManager liveConfig("config/settings.json", std::chrono::seconds(2));
    liveConfig.onReload([&]() {
        std::cout << "  -> reloaded! app_name: "
                  << liveConfig.getString("app_name", "unknown") << "\n";
    });

    std::this_thread::sleep_for(std::chrono::seconds(4));
    std::cout << "\nDone.\n";
    return 0;
}
