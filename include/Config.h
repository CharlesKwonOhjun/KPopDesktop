// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#pragma once
#include <string>
#include <windows.h>

struct AppConfig {
    int  virtualMonitorIndex = -1;   // -1 = not assigned
    int  desktopCount = 3;           // Number of virtual desktops (2~9)

    bool Load(const std::wstring& path);
    bool Save(const std::wstring& path) const;
    static std::wstring GetDefaultPath();
};
