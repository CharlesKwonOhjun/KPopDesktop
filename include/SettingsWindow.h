// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#pragma once
#include <windows.h>
#include <functional>
#include "Config.h"
#include "MonitorHelper.h"

class SettingsWindow {
public:
    using MonitorSelectCallback  = std::function<void()>;
    using DesktopCountCallback   = std::function<void(int newCount)>;
    using DesktopSwitchCallback  = std::function<void(int targetDesktop)>;

    static bool RegisterClass(HINSTANCE hInst);
    static HWND Create(HINSTANCE hInst, AppConfig& config,
                       std::vector<MonitorInfo>& monitors,
                       MonitorSelectCallback onMonitorSelect,
                       DesktopCountCallback onDesktopCount,
                       DesktopSwitchCallback onDesktopSwitch = nullptr);
    static void UpdateStatus(HWND hwnd);
    static void SetDesktopInfo(int current, int total);

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    static constexpr const wchar_t* CLASS_NAME = L"KPopDesktopSettings";
};

struct SettingsData {
    AppConfig*              config;
    std::vector<MonitorInfo>* monitors;
    SettingsWindow::MonitorSelectCallback  onMonitorSelect;
    SettingsWindow::DesktopCountCallback   onDesktopCount;
    SettingsWindow::DesktopSwitchCallback  onDesktopSwitch;
    HINSTANCE               hInst;
};
