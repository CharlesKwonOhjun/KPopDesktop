// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#pragma once
#include <windows.h>
#include <vector>
#include <string>

struct MonitorInfo {
    HMONITOR hMonitor;
    RECT     rect;       // Full monitor area
    RECT     workArea;   // Work area (excluding taskbar)
    int      index;      // 0-based monitor number
    bool     isPrimary;
    bool     isVirtual;  // Whether virtual desktop is assigned
};

class MonitorHelper {
public:
    static std::vector<MonitorInfo> EnumerateMonitors();

private:
    static BOOL CALLBACK MonitorEnumProc(HMONITOR hMonitor, HDC hdc,
                                         LPRECT lpRect, LPARAM lParam);
};
