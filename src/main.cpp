// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.
//
// As a multi-monitor developer based in Korea, virtual desktops have long been
// essential to my workflow. But every solution out there -- including Windows 11's
// native virtual desktop -- switches every monitor at once. For multi-monitor
// power users, that's a dealbreaker: you lose context on your secondary displays
// every time you switch.
//
// What I needed was simple -- spin up and tear down virtual desktops on a single
// monitor, leaving everything else exactly where it is. No feature bloat. No
// unnecessary complexity. Just clean, per-monitor desktop isolation.
//
// Nothing on the market did this. So I built it myself.
//
// That's how KPopDesktop came to be -- a lightweight per-monitor virtual desktop
// manager for Windows 11, built from scratch to solve the one problem nobody
// else cared to fix.

#include <windows.h>
#include <string>
#include "Config.h"
#include "MonitorHelper.h"
#include "OverlayWindow.h"
#include "SettingsWindow.h"
#include "DesktopController.h"
#include "HotkeyManager.h"
#include "OsdWindow.h"

// --recover: Force-restore all hidden normal windows (for crash recovery)
struct RecoverEnumData {
    int recovered;
};

static BOOL CALLBACK RecoverEnumProc(HWND hwnd, LPARAM lParam)
{
    auto* data = reinterpret_cast<RecoverEnumData*>(lParam);

    // Skip windows that are already visible
    if (IsWindowVisible(hwnd)) return TRUE;

    // Check if the window is valid
    if (!IsWindow(hwnd)) return TRUE;

    // Exclude owned windows
    if (GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;

    // Exclude shell/system windows
    wchar_t className[256]{};
    GetClassNameW(hwnd, className, 256);
    if (wcscmp(className, L"Shell_TrayWnd") == 0 ||
        wcscmp(className, L"Shell_SecondaryTrayWnd") == 0 ||
        wcscmp(className, L"Progman") == 0 ||
        wcscmp(className, L"WorkerW") == 0 ||
        wcscmp(className, L"tooltips_class32") == 0 ||
        wcscmp(className, L"IME") == 0 ||
        wcscmp(className, L"MSCTFIME UI") == 0)
        return TRUE;

    // Exclude WS_EX_TOOLWINDOW
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (exStyle & WS_EX_TOOLWINDOW) return TRUE;

    // Exclude windows without a title (invisible helper windows)
    int titleLen = GetWindowTextLengthW(hwnd);
    if (titleLen <= 0) return TRUE;

    // Exclude zero-sized windows
    RECT rect;
    if (!GetWindowRect(hwnd, &rect)) return TRUE;
    if (rect.right - rect.left <= 0 || rect.bottom - rect.top <= 0)
        return TRUE;

    // Restore
    ShowWindow(hwnd, SW_SHOW);
    data->recovered++;

    return TRUE;
}

static int RunRecoverMode()
{
    // First, recover based on the .hidden_windows file
    WindowStore::RecoverFromCrash(WindowStore::GetRecoveryPath());

    // Force-restore any remaining hidden normal windows
    RecoverEnumData data{ 0 };
    EnumWindows(RecoverEnumProc, reinterpret_cast<LPARAM>(&data));

    std::wstring msg;
    if (data.recovered > 0) {
        msg = std::to_wstring(data.recovered)
            + L" hidden window(s) force-recovered.";
    } else {
        msg = L"No hidden windows found to recover.";
    }
    MessageBoxW(nullptr, msg.c_str(), L"KPopDesktop Recovery",
                MB_OK | MB_ICONINFORMATION);
    return 0;
}

static AppConfig g_config;
static std::vector<MonitorInfo> g_monitors;
static HWND g_settingsHwnd = nullptr;
static HINSTANCE g_hInst = nullptr;
static DesktopController g_controller;
static HotkeyManager g_hotkeys;

static void ShowMonitorOverlays()
{
    OverlayWindow::CloseAll();

    g_monitors = MonitorHelper::EnumerateMonitors();
    for (auto& m : g_monitors) {
        m.isVirtual = (m.index == g_config.virtualMonitorIndex);
    }

    OverlayWindow::ShowOverlays(g_hInst, g_monitors,
        [](int monitorIndex, bool isVirtual) {
            if (isVirtual) {
                for (auto& m : g_monitors) {
                    if (m.index != monitorIndex)
                        m.isVirtual = false;
                }
                g_config.virtualMonitorIndex = monitorIndex;
            } else {
                g_config.virtualMonitorIndex = -1;
            }

            g_config.Save(AppConfig::GetDefaultPath());
            g_controller.Init(&g_config, &g_monitors);

            if (g_settingsHwnd && IsWindow(g_settingsHwnd))
                SettingsWindow::UpdateStatus(g_settingsHwnd);

            InvalidateRect(nullptr, nullptr, TRUE);
        });
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR lpCmdLine, int)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    g_hInst = hInst;

    // --recover mode: Force-restore all hidden windows and exit
    if (lpCmdLine && wcsstr(lpCmdLine, L"--recover")) {
        return RunRecoverMode();
    }

    // Recover hidden windows from a previous abnormal termination
    WindowStore::RecoverFromCrash(WindowStore::GetRecoveryPath());

    g_config.Load(AppConfig::GetDefaultPath());

    g_monitors = MonitorHelper::EnumerateMonitors();
    if (g_monitors.empty()) {
        MessageBoxW(nullptr, L"No monitors found.", L"KPopDesktop", MB_ICONERROR);
        return 1;
    }

    for (auto& m : g_monitors) {
        m.isVirtual = (m.index == g_config.virtualMonitorIndex);
    }

    g_controller.Init(&g_config, &g_monitors);

    OverlayWindow::RegisterClass(hInst);
    SettingsWindow::RegisterClass(hInst);
    OsdWindow::RegisterClass(hInst);

    g_controller.SetDesktopCount(g_config.desktopCount);

    g_settingsHwnd = SettingsWindow::Create(hInst, g_config, g_monitors,
                                             ShowMonitorOverlays,
        [](int newCount) {
            g_controller.SetDesktopCount(newCount);
            SettingsWindow::SetDesktopInfo(
                g_controller.GetCurrentDesktop(),
                g_controller.GetDesktopCount());
            if (g_settingsHwnd && IsWindow(g_settingsHwnd))
                SettingsWindow::UpdateStatus(g_settingsHwnd);
        },
        [](int targetDesktop) {
            g_controller.SwitchToDesktop(targetDesktop);

            int cur = g_controller.GetCurrentDesktop();
            int total = g_controller.GetDesktopCount();
            SettingsWindow::SetDesktopInfo(cur, total);

            if (g_settingsHwnd && IsWindow(g_settingsHwnd))
                SettingsWindow::UpdateStatus(g_settingsHwnd);

            // Show OSD on the designated monitor
            for (auto& m : g_monitors) {
                if (m.index == g_config.virtualMonitorIndex) {
                    OsdWindow::Show(g_hInst, m.hMonitor, cur + 1, total);
                    break;
                }
            }
        });

    if (!g_settingsHwnd) {
        MessageBoxW(nullptr, L"Failed to create settings window.", L"KPopDesktop", MB_ICONERROR);
        return 1;
    }

    // Register hotkeys (Ctrl+Alt+Left/Right)
    g_hotkeys.Register(g_settingsHwnd,
        [](HotkeyManager::HotkeyAction action) {
            int dir = (action == HotkeyManager::SWITCH_NEXT) ? 1 : -1;
            g_controller.SwitchDesktop(dir);

            int cur = g_controller.GetCurrentDesktop();
            int total = g_controller.GetDesktopCount();

            SettingsWindow::SetDesktopInfo(cur, total);

            if (g_settingsHwnd && IsWindow(g_settingsHwnd))
                SettingsWindow::UpdateStatus(g_settingsHwnd);

            // Show OSD (top-right of the designated monitor)
            for (auto& m : g_monitors) {
                if (m.index == g_config.virtualMonitorIndex) {
                    OsdWindow::Show(g_hInst, m.hMonitor, cur + 1, total);
                    break;
                }
            }
        });

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_HOTKEY) {
            g_hotkeys.HandleMessage(msg.wParam);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    g_hotkeys.Unregister(g_settingsHwnd);
    g_controller.Shutdown();
    return static_cast<int>(msg.wParam);
}
