// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#include "OverlayWindow.h"
#include <dwmapi.h>
#include <windowsx.h>
#include <string>
#include <unordered_map>

std::vector<HWND> OverlayWindow::s_windows;

struct OverlayData {
    MonitorInfo*                      info;
    OverlayWindow::SelectionCallback  callback;
    bool                              unused_;
};
static std::unordered_map<HWND, OverlayData> s_dataMap;

// ── Color definitions ──
static constexpr COLORREF CLR_BG_NORMAL   = RGB(30, 30, 40);
static constexpr COLORREF CLR_BG_VIRTUAL  = RGB(20, 60, 120);
static constexpr COLORREF CLR_BORDER_NORM = RGB(80, 80, 100);
static constexpr COLORREF CLR_BORDER_VIRT = RGB(0, 160, 255);
static constexpr COLORREF CLR_TEXT_NUM    = RGB(255, 255, 255);
static constexpr COLORREF CLR_TEXT_LABEL  = RGB(160, 160, 180);
static constexpr COLORREF CLR_BADGE       = RGB(0, 160, 255);
static constexpr COLORREF CLR_DONE_BG     = RGB(60, 60, 80);

// Done button hit area (matches the position drawn in PaintOverlay)
static RECT GetDoneBtnRect(int W, int H) {
    int btnW = 120, btnH = 36;
    return { W - btnW - 20, 15, W - 20, 15 + btnH };
}

// Toggle button hit area
static RECT GetToggleBtnRect(int W, int H) {
    int btnW = 340, btnH = 44;
    int btnX = (W - btnW) / 2;
    int btnY = H - 70;
    return { btnX, btnY, btnX + btnW, btnY + btnH };
}

bool OverlayWindow::RegisterClass(HINSTANCE hInst)
{
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance      = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_HAND);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = CLASS_NAME;
    return RegisterClassExW(&wc) != 0;
}

void OverlayWindow::ShowOverlays(HINSTANCE hInst,
                                  std::vector<MonitorInfo>& monitors,
                                  SelectionCallback onSelect)
{
    for (auto& mon : monitors) {
        int w = 500, h = 360;
        int x = mon.rect.left + (mon.rect.right  - mon.rect.left - w) / 2;
        int y = mon.rect.top  + (mon.rect.bottom - mon.rect.top  - h) / 2;

        HWND hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
            CLASS_NAME, L"KPopDesktop", WS_POPUP,
            x, y, w, h,
            nullptr, nullptr, hInst, nullptr);

        if (!hwnd) continue;

        s_dataMap[hwnd] = { &mon, onSelect, false };

        DWORD preference = 2;
        DwmSetWindowAttribute(hwnd, 33, &preference, sizeof(preference));

        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        UpdateWindow(hwnd);
        s_windows.push_back(hwnd);
    }
}

void OverlayWindow::CloseAll()
{
    for (HWND hw : s_windows)
        if (IsWindow(hw)) DestroyWindow(hw);
    s_windows.clear();
    s_dataMap.clear();
}

int OverlayWindow::RunMessageLoop()
{
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

void OverlayWindow::PaintOverlay(HWND hwnd, HDC hdc, const MonitorInfo& info)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    int W = rc.right, H = rc.bottom;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, W, H);
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

    // Background
    COLORREF bgColor = info.isVirtual ? CLR_BG_VIRTUAL : CLR_BG_NORMAL;
    HBRUSH bgBrush = CreateSolidBrush(bgColor);
    FillRect(memDC, &rc, bgBrush);
    DeleteObject(bgBrush);

    // Border
    COLORREF borderColor = info.isVirtual ? CLR_BORDER_VIRT : CLR_BORDER_NORM;
    HPEN borderPen = CreatePen(PS_SOLID, 3, borderColor);
    HPEN oldPen = (HPEN)SelectObject(memDC, borderPen);
    HBRUSH oldBr = (HBRUSH)SelectObject(memDC, GetStockObject(NULL_BRUSH));
    RoundRect(memDC, 1, 1, W - 1, H - 1, 16, 16);
    SelectObject(memDC, oldPen);
    SelectObject(memDC, oldBr);
    DeleteObject(borderPen);

    SetBkMode(memDC, TRANSPARENT);

    // ── Back button ──
    {
        HFONT doneFont = CreateFontW(-16, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        HFONT prevFont = (HFONT)SelectObject(memDC, doneFont);

        RECT doneRect = GetDoneBtnRect(W, H);
        HBRUSH doneBrush = CreateSolidBrush(CLR_DONE_BG);
        HPEN donePen = CreatePen(PS_SOLID, 1, CLR_DONE_BG);
        SelectObject(memDC, doneBrush);
        SelectObject(memDC, donePen);
        RoundRect(memDC, doneRect.left, doneRect.top,
                  doneRect.right, doneRect.bottom, 18, 18);
        DeleteObject(doneBrush);
        DeleteObject(donePen);

        SetTextColor(memDC, RGB(255, 255, 255));
        DrawTextW(memDC, L"\u2190  Back", -1, &doneRect,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(memDC, prevFont);
        DeleteObject(doneFont);
    }

    // ── Monitor number (large) ──
    HFONT bigFont = CreateFontW(
        -140, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(memDC, bigFont);

    std::wstring numStr = std::to_wstring(info.index + 1);
    SetTextColor(memDC, CLR_TEXT_NUM);
    RECT numRect = { 0, 20, W, 180 };
    DrawTextW(memDC, numStr.c_str(), -1, &numRect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(memDC, oldFont);
    DeleteObject(bigFont);

    // ── "Monitor N" label ──
    HFONT labelFont = CreateFontW(
        -24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    SelectObject(memDC, labelFont);

    std::wstring label = L"Monitor " + std::to_wstring(info.index + 1);
    if (info.isPrimary) label += L"  (Primary)";
    SetTextColor(memDC, CLR_TEXT_LABEL);
    RECT labelRect = { 0, 180, W, 220 };
    DrawTextW(memDC, label.c_str(), -1, &labelRect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Resolution
    int resW = info.rect.right - info.rect.left;
    int resH = info.rect.bottom - info.rect.top;
    std::wstring resStr = std::to_wstring(resW) + L" x " + std::to_wstring(resH);
    RECT resRect = { 0, 220, W, 250 };
    DrawTextW(memDC, resStr.c_str(), -1, &resRect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(memDC, oldFont);
    DeleteObject(labelFont);

    // ── Toggle button ──
    HFONT btnFont = CreateFontW(
        -20, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    SelectObject(memDC, btnFont);

    const wchar_t* btnText;
    COLORREF btnBg, btnFg;
    if (info.isVirtual) {
        btnText = L"\u2713  Virtual Desktop Enabled";
        btnBg   = CLR_BADGE;
        btnFg   = RGB(255, 255, 255);
    } else {
        btnText = L"Click to Enable Virtual Desktop";
        btnBg   = RGB(60, 60, 80);
        btnFg   = RGB(180, 180, 200);
    }

    RECT btnRect = GetToggleBtnRect(W, H);
    HBRUSH btnBrush = CreateSolidBrush(btnBg);
    HPEN btnPen = CreatePen(PS_SOLID, 1, btnBg);
    SelectObject(memDC, btnBrush);
    SelectObject(memDC, btnPen);
    RoundRect(memDC, btnRect.left, btnRect.top,
              btnRect.right, btnRect.bottom, 22, 22);
    DeleteObject(btnBrush);
    DeleteObject(btnPen);

    SetTextColor(memDC, btnFg);
    DrawTextW(memDC, btnText, -1, &btnRect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(memDC, oldFont);
    DeleteObject(btnFont);

    BitBlt(hdc, 0, 0, W, H, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

LRESULT CALLBACK OverlayWindow::WndProc(HWND hwnd, UINT msg,
                                          WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        auto it = s_dataMap.find(hwnd);
        if (it != s_dataMap.end())
            PaintOverlay(hwnd, hdc, *it->second.info);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        int mx = GET_X_LPARAM(lp);
        int my = GET_Y_LPARAM(lp);
        RECT rc;
        GetClientRect(hwnd, &rc);

        auto it = s_dataMap.find(hwnd);
        if (it == s_dataMap.end()) break;

        // Check Back button click
        {
            RECT doneRect = GetDoneBtnRect(rc.right, rc.bottom);
            POINT pt = { mx, my };
            if (PtInRect(&doneRect, pt)) {
                CloseAll();
                return 0;
            }
        }

        // Toggle button area clicked -> assign/unassign virtual desktop
        auto& data = it->second;
        data.info->isVirtual = !data.info->isVirtual;
        if (data.callback)
            data.callback(data.info->index, data.info->isVirtual);
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    }

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE)
            CloseAll();
        return 0;

    case WM_DESTROY:
        s_dataMap.erase(hwnd);
        return 0;

    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    return 0;
}
