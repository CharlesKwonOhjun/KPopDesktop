// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#include "Config.h"
#include <fstream>
#include <sstream>

std::wstring AppConfig::GetDefaultPath()
{
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring path(buf);
    auto pos = path.find_last_of(L"\\/");
    if (pos != std::wstring::npos)
        path = path.substr(0, pos + 1);
    path += L"config.cfg";
    return path;
}

bool AppConfig::Load(const std::wstring& path)
{
    std::ifstream ifs(path);
    if (!ifs.is_open()) return false;

    std::string line;
    while (std::getline(ifs, line)) {
        // Parse "key=value"
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);

        if (key == "virtualMonitorIndex") {
            virtualMonitorIndex = std::stoi(val);
        } else if (key == "desktopCount") {
            desktopCount = std::stoi(val);
            if (desktopCount < 2) desktopCount = 2;
            if (desktopCount > 9) desktopCount = 9;
        }
    }
    return true;
}

bool AppConfig::Save(const std::wstring& path) const
{
    std::ofstream ofs(path);
    if (!ofs.is_open()) return false;

    ofs << "virtualMonitorIndex=" << virtualMonitorIndex << "\n";
    ofs << "desktopCount=" << desktopCount << "\n";
    return true;
}
