#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>

struct lua_State;

enum class Level { Info, Warn, Alert };

struct Verdict {
    Level level = Level::Info;
    std::string text;
};

class ScriptEngine {
public:
    explicit ScriptEngine(std::filesystem::path script_path);
    ~ScriptEngine();

    ScriptEngine(const ScriptEngine&) = delete;
    ScriptEngine& operator=(const ScriptEngine&) = delete;

    bool load();

    bool reload_if_changed();

    std::optional<Verdict> handle(const std::string& line);

    bool ok() const { return handle_ref_ >= 0; }
    const std::string& script_name() const { return script_name_; }

    long bump_counter(const std::string& key);

private:
    void open_state();
    void close_state();
    void register_host_api();
    void report_error(const char* what);

    std::filesystem::path path_;
    std::filesystem::file_time_type mtime_{};
    lua_State* L_ = nullptr;
    int handle_ref_ = -1;
    std::string script_name_;
    std::map<std::string, long> counters_;
};

const char* level_name(Level level);
