#define WIN32_LEAN_AND_MEAN
#include <string>
#include <filesystem>
#include <windows.h>

#include "WinUtil.h"

std::string GetDirectory(const std::string& filepath) {
    return std::filesystem::path(filepath).parent_path().string();
}

std::string GetExecutablePath(){
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    std::string fullPath(path);
    size_t pos = fullPath.find_last_of("\\/");
    return (pos != std::string::npos) ? fullPath.substr(0, pos) : "";
}