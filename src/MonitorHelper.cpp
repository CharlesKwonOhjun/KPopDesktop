// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#include "MonitorHelper.h"

BOOL CALLBACK MonitorHelper::MonitorEnumProc(
    HMONITOR hMonitor, HDC /*hdc*/, LPRECT /*lpRect*/, LPARAM lParam)
{
    auto* monitors = reinterpret_cast<std::vector<MonitorInfo>*>(lParam);

    MONITORINFOEXW mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(hMonitor, &mi))
        return TRUE;

    MonitorInfo info{};
    info.hMonitor  = hMonitor;
    info.rect      = mi.rcMonitor;
    info.workArea  = mi.rcWork;
    info.index     = static_cast<int>(monitors->size());
    info.isPrimary = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;
    info.isVirtual = false;

    monitors->push_back(info);
    return TRUE;
}

std::vector<MonitorInfo> MonitorHelper::EnumerateMonitors()
{
    std::vector<MonitorInfo> monitors;
    EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc,
                        reinterpret_cast<LPARAM>(&monitors));
    return monitors;
}
