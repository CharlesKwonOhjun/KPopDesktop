// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#include "HotkeyManager.h"

bool HotkeyManager::Register(HWND hwnd, HotkeyCallback callback)
{
    callback_ = callback;

    // Ctrl+Alt+Right: Next virtual desktop
    if (!RegisterHotKey(hwnd, SWITCH_NEXT, MOD_CONTROL | MOD_ALT, VK_RIGHT))
        return false;
    registeredIds_.push_back(SWITCH_NEXT);

    // Ctrl+Alt+Left: Previous virtual desktop
    if (!RegisterHotKey(hwnd, SWITCH_PREV, MOD_CONTROL | MOD_ALT, VK_LEFT))
        return false;
    registeredIds_.push_back(SWITCH_PREV);

    return true;
}

void HotkeyManager::Unregister(HWND hwnd)
{
    for (int id : registeredIds_) {
        UnregisterHotKey(hwnd, id);
    }
    registeredIds_.clear();
}

void HotkeyManager::HandleMessage(WPARAM hotkeyId)
{
    if (!callback_) return;

    switch (hotkeyId) {
    case SWITCH_NEXT:
        callback_(SWITCH_NEXT);
        break;
    case SWITCH_PREV:
        callback_(SWITCH_PREV);
        break;
    }
}
