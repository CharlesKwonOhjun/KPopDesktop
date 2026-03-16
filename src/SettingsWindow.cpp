// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#include "SettingsWindow.h"
#include <string>
#include <dwmapi.h>
#include <windowsx.h>

static SettingsData* s_data = nullptr;

// ── Apple-inspired Dark Palette ──
static constexpr COLORREF CLR_BG         = RGB(28, 28, 30);
static constexpr COLORREF CLR_BG2        = RGB(44, 44, 46);
static constexpr COLORREF CLR_BG3        = RGB(58, 58, 60);
static constexpr COLORREF CLR_SEPARATOR  = RGB(56, 56, 58);
static constexpr COLORREF CLR_LABEL      = RGB(255, 255, 255);
static constexpr COLORREF CLR_LABEL2     = RGB(152, 152, 157);
static constexpr COLORREF CLR_LABEL3     = RGB(99, 99, 102);
static constexpr COLORREF CLR_ACCENT     = RGB(10, 132, 255);
static constexpr COLORREF CLR_GREEN      = RGB(48, 209, 88);

static int s_currentDesktop = 0;
static int s_totalDesktops = 3;
static int s_hoverBtn = -1;  // -1=none, 0=close, 1=selectMon, 2=minus, 3=plus, 4=quit, 5=pin, 6=minimize, 10-18=desktop1-9
static bool s_pinned = true; // Always-on-top (default ON)

static HBRUSH s_bgBrush  = nullptr;
static HFONT  s_titleFont   = nullptr;
static HFONT  s_subtFont    = nullptr;
static HFONT  s_bodyFont    = nullptr;
static HFONT  s_captionFont = nullptr;
static HFONT  s_btnFont     = nullptr;
static HFONT  s_smallFont   = nullptr;
static HFONT  s_stepperFont = nullptr;

static void CreateFonts()
{
    if (s_titleFont) return;
    s_titleFont   = CreateFontW(-32, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Variable Display");
    s_subtFont    = CreateFontW(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Variable Small");
    s_bodyFont    = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Variable Text");
    s_captionFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Variable Small");
    s_btnFont     = CreateFontW(-15, 0, 0, 0, FW_MEDIUM, 0, 0, 0,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Variable Text");
    s_smallFont   = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Variable Small");
    s_stepperFont = CreateFontW(-20, 0, 0, 0, FW_LIGHT, 0, 0, 0,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
}

static void FillRR(HDC hdc, RECT rc, int r, COLORREF fill, COLORREF border)
{
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HBRUSH ob = (HBRUSH)SelectObject(hdc, br);
    HPEN op = (HPEN)SelectObject(hdc, pen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, r, r);
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(br);
    DeleteObject(pen);
}

// ── Layout ──
static const int W_TOTAL = 460, H_TOTAL = 510;
static RECT GetCloseRect()    { return { 16, 16, 30, 30 }; }
static RECT GetMinimizeRect() { return { 36, 16, 50, 30 }; }
static RECT GetPinRect()      { return { W_TOTAL - 56, 12, W_TOTAL - 16, 34 }; }
static RECT GetSelectRect() { return { 32, 352, W_TOTAL - 32, 402 }; }
static RECT GetQuitRect()   { return { 32, 414, W_TOTAL - 32, 456 }; }
// stepper: bottom-right of the card
static RECT GetMinusRect()  { return { W_TOTAL - 50 - 132, 248, W_TOTAL - 50 - 90, 280 }; }
static RECT GetCountRect()  { return { W_TOTAL - 50 - 90,  248, W_TOTAL - 50 - 42, 280 }; }
static RECT GetPlusRect()   { return { W_TOTAL - 50 - 42,  248, W_TOTAL - 50, 280 }; }

// Desktop number buttons
static const int DSKBTN_W = 36, DSKBTN_H = 32, DSKBTN_GAP = 6, DSKBTN_Y = 300;

static RECT GetDesktopBtnRect(int index, int total)
{
    int totalW = total * DSKBTN_W + (total - 1) * DSKBTN_GAP;
    int startX = (W_TOTAL - totalW) / 2;
    int x = startX + index * (DSKBTN_W + DSKBTN_GAP);
    return { x, DSKBTN_Y, x + DSKBTN_W, DSKBTN_Y + DSKBTN_H };
}

static int HitTest(int x, int y)
{
    POINT pt = { x, y };
    RECT r;
    r = GetCloseRect();    if (PtInRect(&r, pt)) return 0;
    r = GetMinimizeRect(); if (PtInRect(&r, pt)) return 6;
    r = GetSelectRect();   if (PtInRect(&r, pt)) return 1;
    r = GetMinusRect();  if (PtInRect(&r, pt)) return 2;
    r = GetPlusRect();   if (PtInRect(&r, pt)) return 3;
    r = GetQuitRect();   if (PtInRect(&r, pt)) return 4;
    r = GetPinRect();    if (PtInRect(&r, pt)) return 5;
    // Desktop buttons: hit IDs 10..18
    for (int i = 0; i < s_totalDesktops; i++) {
        r = GetDesktopBtnRect(i, s_totalDesktops);
        if (PtInRect(&r, pt)) return 10 + i;
    }
    return -1;
}

bool SettingsWindow::RegisterClass(HINSTANCE hInst)
{
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance      = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.hIcon         = LoadIconW(hInst, L"IDI_APPICON");
    wc.hIconSm       = LoadIconW(hInst, L"IDI_APPICON");
    wc.lpszClassName = CLASS_NAME;
    return RegisterClassExW(&wc) != 0;
}

HWND SettingsWindow::Create(HINSTANCE hInst, AppConfig& config,
                             std::vector<MonitorInfo>& monitors,
                             MonitorSelectCallback onMonitorSelect,
                             DesktopCountCallback onDesktopCount,
                             DesktopSwitchCallback onDesktopSwitch)
{
    s_data = new SettingsData{ &config, &monitors, onMonitorSelect, onDesktopCount, onDesktopSwitch, hInst };
    s_totalDesktops = config.desktopCount;

    int sx = (GetSystemMetrics(SM_CXSCREEN) - W_TOTAL) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - H_TOTAL) / 2;

    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST, CLASS_NAME, L"KPopDesktop",
        WS_POPUP | WS_VISIBLE | WS_MINIMIZEBOX,
        sx, sy, W_TOTAL, H_TOTAL,
        nullptr, nullptr, hInst, nullptr);

    if (hwnd) {
        DWORD pref = 2;
        DwmSetWindowAttribute(hwnd, 33, &pref, sizeof(pref));
        BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
    }
    return hwnd;
}

void SettingsWindow::UpdateStatus(HWND hwnd)
{
    if (!s_data) return;
    InvalidateRect(hwnd, nullptr, FALSE);
}

void SettingsWindow::SetDesktopInfo(int current, int total)
{
    s_currentDesktop = current;
    s_totalDesktops = total;
}

LRESULT CALLBACK SettingsWindow::WndProc(HWND hwnd, UINT msg,
                                          WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        if (!s_bgBrush) s_bgBrush = CreateSolidBrush(CLR_BG);
        CreateFonts();
        TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        int W = rc.right, H = rc.bottom;

        HDC m = CreateCompatibleDC(hdc);
        HBITMAP bm = CreateCompatibleBitmap(hdc, W, H);
        HBITMAP ob = (HBITMAP)SelectObject(m, bm);

        FillRect(m, &rc, s_bgBrush);
        SetBkMode(m, TRANSPARENT);

        // ── Traffic light ──
        {
            COLORREF cc = (s_hoverBtn == 0) ? RGB(255, 59, 48) : RGB(255, 69, 58);
            HBRUSH br = CreateSolidBrush(cc);
            SelectObject(m, br);
            SelectObject(m, GetStockObject(NULL_PEN));
            Ellipse(m, 16, 16, 30, 30);
            DeleteObject(br);
            if (s_hoverBtn == 0) {
                SetTextColor(m, RGB(80, 0, 0));
                HFONT of = (HFONT)SelectObject(m, s_smallFont);
                RECT xr = { 16, 14, 30, 30 };
                DrawTextW(m, L"\u00d7", -1, &xr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(m, of);
            }
        }

        // ── Minimize button (yellow) ──
        {
            COLORREF cc = (s_hoverBtn == 6) ? RGB(255, 214, 10) : RGB(255, 204, 0);
            HBRUSH br = CreateSolidBrush(cc);
            SelectObject(m, br);
            SelectObject(m, GetStockObject(NULL_PEN));
            Ellipse(m, 36, 16, 50, 30);
            DeleteObject(br);
            if (s_hoverBtn == 6) {
                SetTextColor(m, RGB(80, 60, 0));
                HFONT of = (HFONT)SelectObject(m, s_smallFont);
                RECT mr = { 36, 14, 50, 30 };
                DrawTextW(m, L"\u2013", -1, &mr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(m, of);
            }
        }

        // ── Pin button (top-right) ──
        {
            RECT pr = GetPinRect();
            COLORREF fill = s_pinned
                ? (s_hoverBtn == 5 ? RGB(255, 169, 0) : RGB(255, 149, 0))  // orange when pinned
                : (s_hoverBtn == 5 ? CLR_BG3 : CLR_BG2);                   // dim when unpinned
            COLORREF border = s_pinned ? RGB(200, 120, 0) : RGB(68, 68, 72);
            FillRR(m, pr, 8, fill, border);
            SetTextColor(m, s_pinned ? RGB(255, 255, 255) : CLR_LABEL3);
            HFONT of = (HFONT)SelectObject(m, s_smallFont);
            DrawTextW(m, L"PIN", -1, &pr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(m, of);
        }

        // ── Title ──
        HFONT oldF = (HFONT)SelectObject(m, s_titleFont);
        SetTextColor(m, CLR_LABEL);
        RECT tR = { 0, 44, W, 86 };
        DrawTextW(m, L"KPopDesktop", -1, &tR, DT_CENTER | DT_SINGLELINE);

        SelectObject(m, s_subtFont);
        SetTextColor(m, CLR_LABEL3);
        RECT sR = { 0, 90, W, 110 };
        DrawTextW(m, L"Per-Monitor Virtual Desktop Manager", -1, &sR, DT_CENTER | DT_SINGLELINE);

        // ── Card ──
        RECT card = { 32, 124, W - 32, 290 };
        FillRR(m, card, 14, CLR_BG2, RGB(54, 54, 56));

        if (s_data && s_data->config->virtualMonitorIndex >= 0) {
            int idx = s_data->config->virtualMonitorIndex;

            // Green dot + Active
            HBRUSH db = CreateSolidBrush(CLR_GREEN);
            SelectObject(m, db); SelectObject(m, GetStockObject(NULL_PEN));
            Ellipse(m, 50, 144, 60, 154);
            DeleteObject(db);

            SetTextColor(m, CLR_GREEN);
            SelectObject(m, s_smallFont);
            RECT aR = { 66, 140, 200, 158 };
            DrawTextW(m, L"Active", -1, &aR, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            // Monitor
            SelectObject(m, s_btnFont);
            SetTextColor(m, CLR_LABEL);
            std::wstring ml = L"Monitor " + std::to_wstring(idx + 1);
            RECT mR = { 50, 162, W - 50, 182 };
            DrawTextW(m, ml.c_str(), -1, &mR, DT_LEFT | DT_SINGLELINE);

            for (auto& mon : *s_data->monitors) {
                if (mon.index == idx) {
                    int rw = mon.rect.right - mon.rect.left;
                    int rh = mon.rect.bottom - mon.rect.top;
                    std::wstring res = std::to_wstring(rw) + L" \u00d7 " + std::to_wstring(rh);
                    SelectObject(m, s_captionFont);
                    SetTextColor(m, CLR_LABEL2);
                    DrawTextW(m, res.c_str(), -1, &mR, DT_RIGHT | DT_SINGLELINE);
                    break;
                }
            }

            // Sep 1
            HBRUSH sep = CreateSolidBrush(CLR_SEPARATOR);
            RECT s1 = { 50, 190, W - 50, 191 };
            FillRect(m, &s1, sep);

            // Desktop row
            SelectObject(m, s_bodyFont);
            SetTextColor(m, CLR_LABEL2);
            std::wstring dk = L"Desktop  " + std::to_wstring(s_currentDesktop + 1)
                            + L"  /  " + std::to_wstring(s_totalDesktops);
            RECT dR = { 50, 198, W / 2 + 40, 218 };
            DrawTextW(m, dk.c_str(), -1, &dR, DT_LEFT | DT_SINGLELINE);

            SelectObject(m, s_captionFont);
            SetTextColor(m, CLR_LABEL3);
            RECT hR = { W / 2, 198, W - 50, 218 };
            DrawTextW(m, L"Ctrl + Alt + \u2190 \u2192", -1, &hR, DT_RIGHT | DT_SINGLELINE);

            // Sep 2
            RECT s2 = { 50, 228, W - 50, 229 };
            FillRect(m, &s2, sep);
            DeleteObject(sep);

            // Desktops label
            SelectObject(m, s_bodyFont);
            SetTextColor(m, CLR_LABEL2);
            RECT dlR = { 50, 248, 180, 280 };
            DrawTextW(m, L"Desktops", -1, &dlR, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            // [-] N [+] stepper
            RECT minR = GetMinusRect();
            RECT cntR = GetCountRect();
            RECT plsR = GetPlusRect();

            bool canMinus = s_totalDesktops > 2;
            bool canPlus  = s_totalDesktops < 9;

            // minus
            {
                COLORREF f = (s_hoverBtn == 2 && canMinus) ? CLR_BG3 : CLR_BG2;
                COLORREF b = canMinus ? RGB(68, 68, 72) : RGB(48, 48, 50);
                COLORREF t = canMinus ? CLR_LABEL : RGB(58, 58, 60);
                FillRR(m, minR, 10, f, b);
                SetTextColor(m, t);
                HFONT of = (HFONT)SelectObject(m, s_stepperFont);
                DrawTextW(m, L"\u2212", -1, &minR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(m, of);
            }
            // count
            {
                SelectObject(m, s_btnFont);
                SetTextColor(m, CLR_LABEL);
                std::wstring cs = std::to_wstring(s_totalDesktops);
                DrawTextW(m, cs.c_str(), -1, &cntR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            // plus
            {
                COLORREF f = (s_hoverBtn == 3 && canPlus) ? CLR_BG3 : CLR_BG2;
                COLORREF b = canPlus ? RGB(68, 68, 72) : RGB(48, 48, 50);
                COLORREF t = canPlus ? CLR_LABEL : RGB(58, 58, 60);
                FillRR(m, plsR, 10, f, b);
                SetTextColor(m, t);
                HFONT of = (HFONT)SelectObject(m, s_stepperFont);
                DrawTextW(m, L"+", -1, &plsR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(m, of);
            }

        } else {
            SelectObject(m, s_bodyFont);
            SetTextColor(m, CLR_LABEL3);
            RECT eR = { 50, 190, W - 50, 220 };
            DrawTextW(m, L"No monitor selected", -1, &eR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        // ── Desktop number buttons ──
        if (s_data && s_data->config->virtualMonitorIndex >= 0) {
            SelectObject(m, s_btnFont);
            for (int i = 0; i < s_totalDesktops; i++) {
                RECT br = GetDesktopBtnRect(i, s_totalDesktops);
                bool isCurrent = (i == s_currentDesktop);
                bool isHover = (s_hoverBtn == 10 + i);

                COLORREF fill, border, text;
                if (isCurrent) {
                    fill   = isHover ? RGB(20, 145, 255) : CLR_ACCENT;
                    border = RGB(30, 110, 230);
                    text   = RGB(255, 255, 255);
                } else {
                    fill   = isHover ? CLR_BG3 : CLR_BG2;
                    border = RGB(68, 68, 72);
                    text   = CLR_LABEL2;
                }
                FillRR(m, br, 10, fill, border);
                SetTextColor(m, text);
                std::wstring num = std::to_wstring(i + 1);
                DrawTextW(m, num.c_str(), -1, &br, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
        }

        // ── Select Monitor button ──
        {
            RECT r = GetSelectRect();
            COLORREF f = (s_hoverBtn == 1) ? RGB(20, 145, 255) : CLR_ACCENT;
            COLORREF b = RGB(30, 110, 230);
            FillRR(m, r, 14, f, b);
            SetTextColor(m, RGB(255, 255, 255));
            HFONT of = (HFONT)SelectObject(m, s_btnFont);
            DrawTextW(m, L"Select Monitor", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(m, of);
        }

        // ── Quit button ──
        {
            RECT r = GetQuitRect();
            COLORREF f = (s_hoverBtn == 4) ? RGB(52, 52, 54) : RGB(38, 38, 40);
            COLORREF b = RGB(58, 58, 62);
            FillRR(m, r, 12, f, b);
            SetTextColor(m, CLR_LABEL2);
            HFONT of = (HFONT)SelectObject(m, s_btnFont);
            DrawTextW(m, L"Quit", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(m, of);
        }

        // ── Version & Copyright ──
        SelectObject(m, s_smallFont);
        SetTextColor(m, CLR_LABEL3);
        RECT vR = { 0, H - 36, W, H - 22 };
        DrawTextW(m, L"v1.0  \u00b7  Windows 11", -1, &vR, DT_CENTER | DT_SINGLELINE);
        RECT cR = { 0, H - 22, W, H - 8 };
        DrawTextW(m, L"\u00a9 2026 Charles KWON (KWON OhJun)", -1, &cR, DT_CENTER | DT_SINGLELINE);

        SelectObject(m, oldF);
        BitBlt(hdc, 0, 0, W, H, m, 0, 0, SRCCOPY);
        SelectObject(m, ob);
        DeleteObject(bm);
        DeleteDC(m);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_MOUSEMOVE: {
        int btn = HitTest(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (btn != s_hoverBtn) {
            s_hoverBtn = btn;
            // Change cursor
            SetCursor(LoadCursor(nullptr, btn >= 0 ? IDC_HAND : IDC_ARROW));
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        return 0;
    }

    case WM_MOUSELEAVE:
        if (s_hoverBtn != -1) {
            s_hoverBtn = -1;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            SetCursor(LoadCursor(nullptr, s_hoverBtn >= 0 ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;

    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProcW(hwnd, msg, wp, lp);
        if (hit == HTCLIENT) {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &pt);
            if (HitTest(pt.x, pt.y) == -1 && pt.y < 124)
                return HTCAPTION;
        }
        return hit;
    }

    case WM_LBUTTONDOWN: {
        int btn = HitTest(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        switch (btn) {
        case 0: // close
            DestroyWindow(hwnd);
            return 0;
        case 1: // select monitor
            if (s_data && s_data->onMonitorSelect)
                s_data->onMonitorSelect();
            return 0;
        case 2: // minus
            if (s_data && s_totalDesktops > 2) {
                s_totalDesktops--;
                s_data->config->desktopCount = s_totalDesktops;
                s_data->config->Save(AppConfig::GetDefaultPath());
                if (s_data->onDesktopCount)
                    s_data->onDesktopCount(s_totalDesktops);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        case 3: // plus
            if (s_data && s_totalDesktops < 9) {
                s_totalDesktops++;
                s_data->config->desktopCount = s_totalDesktops;
                s_data->config->Save(AppConfig::GetDefaultPath());
                if (s_data->onDesktopCount)
                    s_data->onDesktopCount(s_totalDesktops);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        case 4: // quit
            DestroyWindow(hwnd);
            return 0;
        case 6: // minimize
            ShowWindow(hwnd, SW_MINIMIZE);
            return 0;
        case 5: // pin toggle
            s_pinned = !s_pinned;
            SetWindowPos(hwnd, s_pinned ? HWND_TOPMOST : HWND_NOTOPMOST,
                         0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        default:
            // Desktop buttons (10..18)
            if (btn >= 10 && btn < 10 + s_totalDesktops) {
                int target = btn - 10;
                if (target != s_currentDesktop && s_data && s_data->onDesktopSwitch) {
                    s_data->onDesktopSwitch(target);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            }
            break;
        }
        break;
    }

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        delete s_data;
        s_data = nullptr;
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
