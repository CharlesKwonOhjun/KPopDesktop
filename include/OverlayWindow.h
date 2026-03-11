// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#pragma once
#include <windows.h>
#include <vector>
#include <functional>
#include "MonitorHelper.h"

// Overlay window that displays a large number on each monitor.
// Clicking assigns/unassigns the monitor as the virtual desktop target.

class OverlayWindow {
public:
    using SelectionCallback = std::function<void(int monitorIndex, bool isVirtual)>;

    static bool RegisterClass(HINSTANCE hInst);
    static void ShowOverlays(HINSTANCE hInst,
                             std::vector<MonitorInfo>& monitors,
                             SelectionCallback onSelect);
    static void CloseAll();
    static int  RunMessageLoop();

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static void PaintOverlay(HWND hwnd, HDC hdc, const MonitorInfo& info);

    static constexpr const wchar_t* CLASS_NAME = L"KPopDesktopOverlay";
    static std::vector<HWND> s_windows;
};
