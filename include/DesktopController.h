// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#pragma once
#include <windows.h>
#include "Config.h"
#include "MonitorHelper.h"
#include "WindowStore.h"
#include "HotkeyManager.h"

class DesktopController {
public:
    void Init(AppConfig* config, std::vector<MonitorInfo>* monitors);
    void SwitchDesktop(int direction); // +1 = next, -1 = prev
    void SwitchToDesktop(int targetDesktop); // Jump to specific desktop
    int  GetCurrentDesktop() const { return currentDesktop_; }
    int  GetDesktopCount() const { return store_.GetDesktopCount(); }
    void SetDesktopCount(int n) { store_.SetDesktopCount(n); if (currentDesktop_ >= n) currentDesktop_ = n - 1; }
    void Shutdown() { store_.RestoreAll(); currentDesktop_ = 0; }

private:
    AppConfig*              config_ = nullptr;
    std::vector<MonitorInfo>* monitors_ = nullptr;
    WindowStore             store_;
    int                     currentDesktop_ = 0;

    MonitorInfo* GetVirtualMonitor();
};
