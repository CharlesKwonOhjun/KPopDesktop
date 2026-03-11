// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#include "WindowStore.h"
#include <fstream>
#include <string>

BOOL CALLBACK WindowStore::EnumWindowsProc(HWND hwnd, LPARAM lParam)
{
    auto* data = reinterpret_cast<EnumData*>(lParam);

    // Only visible top-level windows
    if (!IsWindowVisible(hwnd)) return TRUE;

    // Exclude owned windows (popup menus, etc.)
    if (GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;

    // Include minimized windows, but exclude zero-sized windows
    RECT rect;
    if (!GetWindowRect(hwnd, &rect)) return TRUE;
    if (rect.right - rect.left <= 0 || rect.bottom - rect.top <= 0)
        return TRUE;

    // Exclude our own app (KPopDesktop) windows
    wchar_t className[256]{};
    GetClassNameW(hwnd, className, 256);
    if (wcscmp(className, L"KPopDesktopOverlay") == 0 ||
        wcscmp(className, L"KPopDesktopSettings") == 0 ||
        wcscmp(className, L"KPopDesktopOSD") == 0)
        return TRUE;

    // Exclude shell windows (taskbar, desktop, etc.)
    if (wcscmp(className, L"Shell_TrayWnd") == 0 ||
        wcscmp(className, L"Shell_SecondaryTrayWnd") == 0 ||
        wcscmp(className, L"Progman") == 0 ||
        wcscmp(className, L"WorkerW") == 0)
        return TRUE;

    // Exclude WS_EX_TOOLWINDOW style windows
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (exStyle & WS_EX_TOOLWINDOW) return TRUE;

    // Check if the window is on the target monitor
    HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    if (hMon == data->targetMonitor) {
        data->result->push_back(hwnd);
    }

    return TRUE;
}

std::vector<HWND> WindowStore::CollectWindowsOnMonitor(HMONITOR hMonitor)
{
    std::vector<HWND> result;
    EnumData data{ hMonitor, &result };
    EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&data));
    return result;
}

void WindowStore::SaveAndHide(int desktopId, HMONITOR hMonitor)
{
    auto windows = CollectWindowsOnMonitor(hMonitor);

    std::vector<WindowState> states;
    for (HWND hwnd : windows) {
        WindowState ws{};
        ws.hwnd = hwnd;
        GetWindowRect(hwnd, &ws.rect);
        ws.wasVisible = IsWindowVisible(hwnd) != FALSE;
        states.push_back(ws);

        // Hide
        ShowWindow(hwnd, SW_HIDE);
    }

    store_[desktopId] = std::move(states);

    // Update crash recovery file
    SaveHiddenList(GetRecoveryPath());
}

void WindowStore::Restore(int desktopId)
{
    auto it = store_.find(desktopId);
    if (it == store_.end()) return;

    for (auto& ws : it->second) {
        if (!IsWindow(ws.hwnd)) continue;
        if (ws.wasVisible) {
            ShowWindow(ws.hwnd, SW_SHOW);
        }
    }
}

bool WindowStore::HasDesktop(int desktopId) const
{
    return store_.find(desktopId) != store_.end();
}

void WindowStore::RestoreAll()
{
    for (auto& [id, states] : store_) {
        for (auto& ws : states) {
            if (!IsWindow(ws.hwnd)) continue;
            if (ws.wasVisible)
                ShowWindow(ws.hwnd, SW_SHOW);
        }
    }
    store_.clear();

    // Delete recovery file (normal shutdown)
    DeleteFileW(GetRecoveryPath().c_str());
}

std::wstring WindowStore::GetRecoveryPath()
{
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring path(buf);
    auto pos = path.find_last_of(L"\\/");
    if (pos != std::wstring::npos)
        path = path.substr(0, pos + 1);
    path += L".hidden_windows";
    return path;
}

void WindowStore::SaveHiddenList(const std::wstring& path)
{
    std::ofstream ofs(path);
    if (!ofs.is_open()) return;

    for (auto& [id, states] : store_) {
        for (auto& ws : states) {
            if (!IsWindow(ws.hwnd)) continue;
            // Save HWND as an integer
            ofs << reinterpret_cast<uintptr_t>(ws.hwnd) << "\n";
        }
    }
}

void WindowStore::RecoverFromCrash(const std::wstring& path)
{
    std::ifstream ifs(path);
    if (!ifs.is_open()) return;

    int recovered = 0;
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        uintptr_t val = std::stoull(line);
        HWND hwnd = reinterpret_cast<HWND>(val);

        if (IsWindow(hwnd) && !IsWindowVisible(hwnd)) {
            ShowWindow(hwnd, SW_SHOW);
            recovered++;
        }
    }
    ifs.close();

    // Delete recovery file
    DeleteFileW(path.c_str());

    if (recovered > 0) {
        std::wstring msg = std::to_wstring(recovered)
            + L" hidden window(s) recovered from previous session.";
        MessageBoxW(nullptr, msg.c_str(), L"KPopDesktop Recovery",
                    MB_OK | MB_ICONINFORMATION);
    }
}

void WindowStore::Clear()
{
    store_.clear();
}
