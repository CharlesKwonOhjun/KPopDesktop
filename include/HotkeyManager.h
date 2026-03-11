// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#pragma once
#include <windows.h>
#include <functional>
#include <vector>

class HotkeyManager {
public:
    enum HotkeyAction {
        SWITCH_NEXT = 1,
        SWITCH_PREV = 2,
    };

    using HotkeyCallback = std::function<void(HotkeyAction)>;

    bool Register(HWND hwnd, HotkeyCallback callback);
    void Unregister(HWND hwnd);
    void HandleMessage(WPARAM hotkeyId);

private:
    HotkeyCallback callback_;
    std::vector<int> registeredIds_;
};
