// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#pragma once
#include <windows.h>
#include <vector>
#include <unordered_map>
#include "MonitorHelper.h"

struct WindowState {
    HWND  hwnd;
    RECT  rect;       // Original position/size
    bool  wasVisible;
};

struct VirtualScreen {
    int                       id;
    std::vector<WindowState>  windows;
};

class WindowStore {
public:
    // Collect the list of current top-level windows on the specified monitor
    static std::vector<HWND> CollectWindowsOnMonitor(HMONITOR hMonitor);

    // Save and hide the windows of the current virtual desktop
    void SaveAndHide(int desktopId, HMONITOR hMonitor);

    // Restore the windows of the target virtual desktop
    void Restore(int desktopId);

    // Check if the virtual desktop exists
    bool HasDesktop(int desktopId) const;

    // Number of virtual desktops
    int GetDesktopCount() const { return desktopCount_; }
    void SetDesktopCount(int n) { desktopCount_ = n; }

    // Restore all hidden windows across all virtual desktops (on shutdown)
    void RestoreAll();

    // Save/restore hidden HWND list to file (for crash recovery)
    void SaveHiddenList(const std::wstring& path);
    static void RecoverFromCrash(const std::wstring& path);
    static std::wstring GetRecoveryPath();

    // Clear/reset
    void Clear();

private:
    // desktopId -> saved window states
    std::unordered_map<int, std::vector<WindowState>> store_;
    int desktopCount_ = 3;  // Default number of virtual desktops

    static BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam);

    struct EnumData {
        HMONITOR              targetMonitor;
        std::vector<HWND>*    result;
    };
};
