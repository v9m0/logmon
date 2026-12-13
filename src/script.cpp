#include "script.hpp"

#include <chrono>
#include <cstring>
#include <iostream>

extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}

#if LUA_VERSION_NUM < 504
#error "Нужна Lua 5.4 или новее"
#endif

namespace {

ScriptEngine* engine_from_upvalue(lua_State* L) {
    void* p = lua_touserdata(L, lua_upvalueindex(1));
    return static_cast<ScriptEngine*>(p);
}

int l_host_count(lua_State* L) {
    ScriptEngine* self = engine_from_upvalue(L);
    const char* key = luaL_checkstring(L, 1);
    if (self == nullptr) {
        lua_pushinteger(L, 0);
        return 1;
    }
    lua_pushinteger(L, static_cast<lua_Integer>(self->bump_counter(key)));
    return 1;
}

Level parse_level(const char* s) {
    if (s == nullptr) return Level::Info;
    if (std::strcmp(s, "alert") == 0) return Level::Alert;
    if (std::strcmp(s, "warn") == 0) return Level::Warn;
    return Level::Info;
}

}

const char* level_name(Level level) {
    switch (level) {
        case Level::Alert: return "ALERT";
        case Level::Warn:  return "WARN ";
        case Level::Info:  return "INFO ";
    }
    return "INFO ";
}

ScriptEngine::ScriptEngine(std::filesystem::path script_path)
    : path_(std::move(script_path)) {}

ScriptEngine::~ScriptEngine() { close_state(); }

void ScriptEngine::open_state() {
    L_ = luaL_newstate();
    luaL_openlibs(L_);
    register_host_api();
}

void ScriptEngine::close_state() {
    if (L_ != nullptr) {
        lua_close(L_);
        L_ = nullptr;
    }
    handle_ref_ = -1;
}

void ScriptEngine::register_host_api() {
    lua_createtable(L_, 0, 1);

    lua_pushlightuserdata(L_, this);
    lua_pushcclosure(L_, l_host_count, 1);
    lua_setfield(L_, -2, "count");

    lua_setglobal(L_, "host");
}

void ScriptEngine::report_error(const char* what) {
    const char* msg = lua_tostring(L_, -1);
    std::cerr << "[расширение] " << what << ": " << (msg ? msg : "неизвестная ошибка") << '\n';
    lua_pop(L_, 1);
}

bool ScriptEngine::load() {

    close_state();
    open_state();

    std::error_code ec;
    mtime_ = std::filesystem::last_write_time(path_, ec);
    script_name_ = path_.filename().string();

    if (luaL_loadfile(L_, path_.string().c_str()) != LUA_OK) {
        report_error("не удалось разобрать файл");
        return false;
    }

    if (lua_pcall(L_, 0, 1, 0) != LUA_OK) {
        report_error("ошибка при выполнении файла");
        return false;
    }

    if (!lua_istable(L_, -1)) {
        std::cerr << "[расширение] скрипт должен вернуть таблицу (см. README)\n";
        lua_pop(L_, 1);
        return false;
    }

    lua_pushliteral(L_, "name");
    lua_rawget(L_, -2);
    if (lua_isstring(L_, -1)) {
        script_name_ = lua_tostring(L_, -1);
    }
    lua_pop(L_, 1);

    lua_pushliteral(L_, "handle");
    lua_rawget(L_, -2);
    if (!lua_isfunction(L_, -1)) {
        std::cerr << "[расширение] в таблице нет функции handle\n";
        lua_pop(L_, 2);
        return false;
    }
    handle_ref_ = luaL_ref(L_, LUA_REGISTRYINDEX);

    lua_pop(L_, 1);
    return true;
}

bool ScriptEngine::reload_if_changed() {
    std::error_code ec;
    const auto now = std::filesystem::last_write_time(path_, ec);
    if (ec) return false;
    if (now == mtime_) return false;

    std::cerr << "\n[расширение] перезагрузка после изменения файла: " << path_.filename().string() << '\n';
    load();
    return true;
}

long ScriptEngine::bump_counter(const std::string& key) {
    return ++counters_[key];
}

std::optional<Verdict> ScriptEngine::handle(const std::string& line) {
    if (!ok()) return std::nullopt;

    lua_rawgeti(L_, LUA_REGISTRYINDEX, handle_ref_);

    lua_pushlstring(L_, line.data(), line.size());

    if (lua_pcall(L_, 1, 2, 0) != LUA_OK) {
        report_error("ошибка в handle(), строка пропущена");
        return std::nullopt;
    }

    std::optional<Verdict> result;

    if (!lua_isnil(L_, -2)) {
        Verdict v;
        v.level = parse_level(lua_isstring(L_, -2) ? lua_tostring(L_, -2) : nullptr);
        v.text = lua_isstring(L_, -1) ? lua_tostring(L_, -1) : line;
        result = std::move(v);
    }
    lua_pop(L_, 2);

    return result;
}
