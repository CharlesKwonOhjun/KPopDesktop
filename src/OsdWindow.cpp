// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#include "OsdWindow.h"
#include <dwmapi.h>
#include <string>

HWND  OsdWindow::s_hwnd = nullptr;
int   OsdWindow::s_desktopNum = 0;
int   OsdWindow::s_totalDesktops = 0;
DWORD OsdWindow::s_showTick = 0;

static constexpr COLORREF CLR_OSD_BG   = RGB(20, 20, 30);
static constexpr COLORREF CLR_OSD_NUM  = RGB(0, 180, 255);
static constexpr COLORREF CLR_OSD_TEXT = RGB(140, 140, 160);

bool OsdWindow::RegisterClass(HINSTANCE hInst)
{
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance      = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = CLASS_NAME;
    return RegisterClassExW(&wc) != 0;
}

void OsdWindow::Show(HINSTANCE hInst, HMONITOR hMonitor,
                      int desktopNum, int totalDesktops)
{
    s_desktopNum = desktopNum;
    s_totalDesktops = totalDesktops;

    // Monitor coordinates
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(hMonitor, &mi);

    int w = 120, h = 80;
    int x = mi.rcWork.right - w - 20;
    int y = mi.rcWork.top + 20;

    if (s_hwnd && IsWindow(s_hwnd)) {
        // Reuse existing OSD
        KillTimer(s_hwnd, TIMER_FADE);
        SetWindowPos(s_hwnd, HWND_TOPMOST, x, y, w, h, SWP_SHOWWINDOW);
        SetLayeredWindowAttributes(s_hwnd, 0, 230, LWA_ALPHA);
        InvalidateRect(s_hwnd, nullptr, TRUE);
    } else {
        s_hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT,
            CLASS_NAME, L"", WS_POPUP,
            x, y, w, h,
            nullptr, nullptr, hInst, nullptr);

        if (!s_hwnd) return;

        // Rounded corners
        DWORD pref = 2;
        DwmSetWindowAttribute(s_hwnd, 33, &pref, sizeof(pref));

        SetLayeredWindowAttributes(s_hwnd, 0, 230, LWA_ALPHA);
        ShowWindow(s_hwnd, SW_SHOWNOACTIVATE);
    }

    s_showTick = GetTickCount();
    SetTimer(s_hwnd, TIMER_FADE, 30, FadeTimerProc);
}

void CALLBACK OsdWindow::FadeTimerProc(HWND hwnd, UINT, UINT_PTR, DWORD)
{
    DWORD elapsed = GetTickCount() - s_showTick;

    if (elapsed < (DWORD)DISPLAY_MS) {
        // Still displaying
        return;
    }

    DWORD fadeElapsed = elapsed - DISPLAY_MS;
    if (fadeElapsed >= (DWORD)FADE_MS) {
        // Fully faded out
        KillTimer(hwnd, TIMER_FADE);
        ShowWindow(hwnd, SW_HIDE);
        return;
    }

    // Fade out
    BYTE alpha = (BYTE)(230 - (230 * fadeElapsed / FADE_MS));
    SetLayeredWindowAttributes(hwnd, 0, alpha, LWA_ALPHA);
}

LRESULT CALLBACK OsdWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        int W = rc.right, H = rc.bottom;

        // Double buffering
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBmp = CreateCompatibleBitmap(hdc, W, H);
        HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

        // Background
        HBRUSH bg = CreateSolidBrush(CLR_OSD_BG);
        FillRect(memDC, &rc, bg);
        DeleteObject(bg);

        // Border
        HPEN pen = CreatePen(PS_SOLID, 2, RGB(0, 120, 200));
        HPEN oldPen = (HPEN)SelectObject(memDC, pen);
        HBRUSH oldBr = (HBRUSH)SelectObject(memDC, GetStockObject(NULL_BRUSH));
        RoundRect(memDC, 0, 0, W, H, 14, 14);
        SelectObject(memDC, oldPen);
        SelectObject(memDC, oldBr);
        DeleteObject(pen);

        SetBkMode(memDC, TRANSPARENT);

        // Large number
        HFONT numFont = CreateFontW(-40, 0, 0, 0, FW_BOLD, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        HFONT oldFont = (HFONT)SelectObject(memDC, numFont);
        SetTextColor(memDC, CLR_OSD_NUM);

        std::wstring numStr = std::to_wstring(s_desktopNum);
        RECT numRect = { 0, 5, W, 55 };
        DrawTextW(memDC, numStr.c_str(), -1, &numRect,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(memDC, oldFont);
        DeleteObject(numFont);

        // "Desktop N/M" label
        HFONT lblFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        SelectObject(memDC, lblFont);
        SetTextColor(memDC, CLR_OSD_TEXT);

        std::wstring label = L"Desktop " + std::to_wstring(s_desktopNum)
                           + L"/" + std::to_wstring(s_totalDesktops);
        RECT lblRect = { 0, 52, W, 72 };
        DrawTextW(memDC, label.c_str(), -1, &lblRect,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(memDC, oldFont);
        DeleteObject(lblFont);

        BitBlt(hdc, 0, 0, W, H, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBmp);
        DeleteObject(memBmp);
        DeleteDC(memDC);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        s_hwnd = nullptr;
        return 0;

    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}
