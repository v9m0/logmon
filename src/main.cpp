#include <cstring>
#include <iostream>

#include "monitor.hpp"

namespace {

bool need_value(int argc, int i, const char* flag) {
    if (i + 1 < argc) return true;
    std::cerr << "у параметра " << flag << " нет значения\n";
    return false;
}

}

int main(int argc, char** argv) {
    MonitorOptions opts;

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];

        if (std::strcmp(a, "--rules") == 0) {
            if (!need_value(argc, i, a)) return 2;
            opts.rules = argv[++i];
        } else if (std::strcmp(a, "--file") == 0) {
            if (!need_value(argc, i, a)) return 2;
            opts.file = argv[++i];
        } else if (std::strcmp(a, "--follow") == 0 || std::strcmp(a, "-f") == 0) {
            opts.follow = true;
        } else {
            std::cerr << "неизвестный параметр: " << a << "\n";
            return 2;
        }
    }

    if (opts.rules.empty()) {
        std::cerr << "не указан --rules\n";
        return 2;
    }
    if (opts.follow && opts.file.empty()) {
        std::cerr << "--follow работает только с --file\n";
        return 2;
    }

    return run_monitor(opts);
}
