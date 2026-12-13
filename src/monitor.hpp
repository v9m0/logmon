#pragma once

#include <filesystem>
#include <string>

struct MonitorOptions {
    std::filesystem::path rules;
    std::filesystem::path file;
    bool follow = false;
};

int run_monitor(const MonitorOptions& opts);
