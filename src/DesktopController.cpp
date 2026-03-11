// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#include "DesktopController.h"

void DesktopController::Init(AppConfig* config, std::vector<MonitorInfo>* monitors)
{
    config_ = config;
    monitors_ = monitors;
    currentDesktop_ = 0;
}

MonitorInfo* DesktopController::GetVirtualMonitor()
{
    if (!monitors_ || !config_ || config_->virtualMonitorIndex < 0)
        return nullptr;

    for (auto& m : *monitors_) {
        if (m.index == config_->virtualMonitorIndex)
            return &m;
    }
    return nullptr;
}

void DesktopController::SwitchDesktop(int direction)
{
    MonitorInfo* mon = GetVirtualMonitor();
    if (!mon) return;

    int count = store_.GetDesktopCount();
    if (count <= 1) return;

    int prevDesktop = currentDesktop_;
    int nextDesktop = (currentDesktop_ + direction + count) % count;

    if (nextDesktop == prevDesktop) return;

    // 1. Save and hide the windows of the current virtual desktop
    store_.SaveAndHide(prevDesktop, mon->hMonitor);

    // 2. Restore the windows of the target virtual desktop
    store_.Restore(nextDesktop);

    currentDesktop_ = nextDesktop;
}

void DesktopController::SwitchToDesktop(int targetDesktop)
{
    MonitorInfo* mon = GetVirtualMonitor();
    if (!mon) return;

    int count = store_.GetDesktopCount();
    if (targetDesktop < 0 || targetDesktop >= count) return;
    if (targetDesktop == currentDesktop_) return;

    store_.SaveAndHide(currentDesktop_, mon->hMonitor);
    store_.Restore(targetDesktop);
    currentDesktop_ = targetDesktop;
}
