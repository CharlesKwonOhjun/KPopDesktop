// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#pragma once
#include <windows.h>

class OsdWindow {
public:
    static bool RegisterClass(HINSTANCE hInst);
    // Briefly display the desktop number in the top-right of the specified monitor
    static void Show(HINSTANCE hInst, HMONITOR hMonitor,
                     int desktopNum, int totalDesktops);

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static void CALLBACK FadeTimerProc(HWND hwnd, UINT msg, UINT_PTR id, DWORD time);

    static constexpr const wchar_t* CLASS_NAME = L"KPopDesktopOSD";
    static constexpr UINT_PTR TIMER_FADE = 100;
    static constexpr int DISPLAY_MS = 800;   // Display duration
    static constexpr int FADE_MS   = 200;    // Fade-out duration

    static HWND s_hwnd;
    static int  s_desktopNum;
    static int  s_totalDesktops;
    static DWORD s_showTick;
};
