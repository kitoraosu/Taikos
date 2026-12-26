#pragma once

#include <iostream>
#include <sstream>
#include <cmath>
#include <functional>
#include <algorithm>
#include <optional>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#include <climits>
#endif

namespace fs = std::filesystem;

// path::string() can throw on Windows for filenames containing characters
// outside the current ANSI code page. Paths in databases are stored as UTF-8.
inline std::string pathToUtf8(const fs::path& path) {
    const auto u8 = path.u8string();

    return std::string(
        reinterpret_cast<const char*>(u8.data()),
        u8.size()
    );
}

inline fs::path pathFromUtf8(const std::string& value) {
    try {
        return fs::u8path(value);
    } catch (...) {
        return fs::path(value);
    }
}

// Old databases may contain ANSI-encoded paths.
inline fs::path pathFromStored(const std::string& value) {
    const fs::path utf8 = pathFromUtf8(value);

    std::error_code ec;

    if (!value.empty() && fs::exists(utf8, ec))
        return utf8;

    try {
        return fs::path(value); // Legacy ANSI database entry.
    } catch (...) {
        return {};
    }
}

inline bool checkFileExist(const fs::path& path) {
    std::error_code ec;
    return fs::exists(path, ec) && fs::is_regular_file(path, ec);
}

inline bool checkFolderExist(const fs::path& path) {
    std::error_code ec;
    return fs::exists(path, ec) && fs::is_directory(path, ec);
}

// Алиас для обратной совместимости
inline bool chechFileExist(const fs::path& path) {
    return checkFileExist(path);
}

inline fs::path get_executable_path() {
#ifdef _WIN32
    WCHAR buffer[MAX_PATH];
    DWORD len = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (len > 0) {
        return fs::path(buffer).parent_path();
    }
    return fs::current_path();
#elif defined(__APPLE__)
    char buffer[PATH_MAX];
    uint32_t size = sizeof(buffer);
    if (_NSGetExecutablePath(buffer, &size) == 0) {
        return fs::path(buffer).parent_path();
    }
    return fs::current_path();
#else
    char buffer[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", buffer, PATH_MAX);
    if (count != -1) {
        buffer[count] = '\0';
        return fs::path(buffer).parent_path();
    }
    return fs::current_path();
#endif
}

inline fs::path resolve_asset_path(const fs::path& rel) {
    std::error_code ec;
    fs::path p1 = get_executable_path() / rel;
    if (fs::exists(p1, ec)) return p1;

    fs::path p2 = fs::current_path() / rel;
    if (fs::exists(p2, ec)) return p2;

    return p1;
}

inline fs::path get_songs_path() {
    std::error_code ec;
    fs::path p1 = get_executable_path() / "Songs";
    if (fs::exists(p1, ec) && fs::is_directory(p1, ec)) return p1;

    fs::path p2 = fs::current_path() / "Songs";
    if (fs::exists(p2, ec) && fs::is_directory(p2, ec)) return p2;

    // Если папки нет, создаем её в executable path (или текущей директории)
    fs::create_directories(p1, ec);
    if (!ec) return p1;

    fs::create_directories(p2, ec);
    return p2;
}

inline void removeSpaces(std::string& line) {
    size_t colon_pos = line.find(':');
    if (colon_pos != std::string::npos) {
        size_t first_non_space = line.find_first_not_of(" \t", colon_pos + 1);
        if (first_non_space != std::string::npos)
            line.erase(colon_pos + 1, first_non_space - colon_pos - 1);
        else
            line.erase(colon_pos + 1);
    }
}

inline std::string trimString(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

inline std::vector<std::string> split(const std::string& input, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::stringstream ss(input);
    while (std::getline(ss, token, delimiter))
        tokens.push_back(token);
    return tokens;
}
