cmake_minimum_required(VERSION 3.16)
project(logmon LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(EXISTS "/opt/homebrew/opt/lua@5.4/lib/pkgconfig")
    set(ENV{PKG_CONFIG_PATH} "/opt/homebrew/opt/lua@5.4/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
elseif(EXISTS "/usr/local/opt/lua@5.4/lib/pkgconfig")
    set(ENV{PKG_CONFIG_PATH} "/usr/local/opt/lua@5.4/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
endif()

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    foreach(candidate lua5.4 lua-5.4 lua54 lua)
        if(NOT LUA_FOUND)
            pkg_check_modules(LUA QUIET ${candidate})
        endif()
    endforeach()
endif()

if(NOT LUA_FOUND)
    find_package(Lua 5.4 REQUIRED)
    set(LUA_INCLUDE_DIRS ${LUA_INCLUDE_DIR})
endif()

message(STATUS "Lua: ${LUA_VERSION} | include=${LUA_INCLUDE_DIRS} | libs=${LUA_LIBRARIES}")

add_executable(logmon
    src/main.cpp
    src/script.cpp
    src/monitor.cpp
)

target_include_directories(logmon PRIVATE ${LUA_INCLUDE_DIRS} src)
target_link_directories(logmon PRIVATE ${LUA_LIBRARY_DIRS})
target_link_libraries(logmon PRIVATE ${LUA_LIBRARIES})

if(NOT MSVC)
    target_compile_options(logmon PRIVATE -Wall -Wextra)
endif()
