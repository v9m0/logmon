#include "monitor.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <ctime>
#include <fstream>
#include <iostream>
#include <thread>

#include "script.hpp"

namespace {

constexpr std::chrono::milliseconds poll_interval{200};

std::atomic<bool> g_stop{false};

void on_signal(int) { g_stop = true; }

std::string clock_now() {
    const std::time_t t = std::time(nullptr);
    char buf[16];
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::strftime(buf, sizeof(buf), "%H:%M:%S", &tm);
    return buf;
}

void print_verdict(const Verdict& v) {
    std::cout << clock_now() << "  " << level_name(v.level) << "  " << v.text << '\n';
    std::cout.flush();
}

void process_line(ScriptEngine& engine, const std::string& line) {
    if (auto verdict = engine.handle(line)) {
        print_verdict(*verdict);
    }
}

class ReloadTimer {
public:
    void maybe_reload(ScriptEngine& engine) {
        const auto now = std::chrono::steady_clock::now();
        if (now - last_ < poll_interval) return;
        last_ = now;
        engine.reload_if_changed();
    }

private:
    std::chrono::steady_clock::time_point last_{};
};

int run_follow(ScriptEngine& engine, const MonitorOptions& opts) {
    std::ifstream in(opts.file);
    if (!in) {
        std::cerr << "не удалось открыть файл: " << opts.file << '\n';
        return 1;
    }

    ReloadTimer timer;
    std::string line;

    while (!g_stop) {
        timer.maybe_reload(engine);
        const std::streampos before = in.tellg();

        if (std::getline(in, line)) {
            if (in.eof()) {

                in.clear();
                in.seekg(before);
            } else {
                process_line(engine, line);
                continue;
            }
        } else {
            in.clear();
        }

        std::error_code ec;
        const auto size = std::filesystem::file_size(opts.file, ec);
        if (!ec && static_cast<std::streamoff>(size) < static_cast<std::streamoff>(before)) {
            std::cerr << "[монитор] файл обрезан. Чтение с начала.\n";
            in.close();
            in.open(opts.file);
        }

        std::this_thread::sleep_for(poll_interval);
    }
    return 0;
}

int run_once(ScriptEngine& engine, const MonitorOptions& opts) {
    std::ifstream file;
    std::istream* in = &std::cin;

    if (!opts.file.empty()) {
        file.open(opts.file);
        if (!file) {
            std::cerr << "не удалось открыть файл: " << opts.file << '\n';
            return 1;
        }
        in = &file;
    }

    ReloadTimer timer;
    std::string line;
    while (!g_stop && std::getline(*in, line)) {
        timer.maybe_reload(engine);
        process_line(engine, line);
    }
    return 0;
}

}

int run_monitor(const MonitorOptions& opts) {
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    ScriptEngine engine(opts.rules);
    engine.load();

    std::cerr << "[монитор] расширение: " << engine.script_name() << " (" << opts.rules.string() << ")\n";
    if (opts.follow) {
        std::cerr << "[монитор] режим слежения: " << opts.file.string()
                  << ". Ctrl+C — выход.\n";
    }

    return opts.follow ? run_follow(engine, opts) : run_once(engine, opts);
}
