# KPopDesktop

**Per-Monitor Virtual Desktop Manager for Windows 11**

## Why KPopDesktop?

As a multi-monitor developer based in Korea, virtual desktops have long been essential to my workflow. But every solution out there — including Windows 11's native virtual desktop — switches *every* monitor at once. For multi-monitor power users, that's a dealbreaker: you lose context on your secondary displays every time you switch.

What I needed was simple — spin up and tear down virtual desktops on a *single* monitor, leaving everything else exactly where it is. No feature bloat. No unnecessary complexity. Just clean, per-monitor desktop isolation.

Nothing on the market did this. So I built it myself.

That's how **KPopDesktop** came to be — a lightweight per-monitor virtual desktop manager for Windows 11, built from scratch to solve the one problem nobody else cared to fix.

## Features

- **Per-monitor virtual desktops** — Switch desktops on a single designated monitor while all other monitors remain untouched
- **Adjustable desktop count** — Create 2 to 9 virtual desktops via a simple stepper control
- **Direct desktop jump** — Click numbered buttons in the settings window to jump to any desktop instantly
- **Global hotkeys** — `Ctrl+Alt+Left/Right` to switch desktops instantly
- **On-screen display** — Brief OSD notification on desktop switch with fade-out animation
- **Apple-inspired dark UI** — Clean, modern settings window with custom-painted controls
- **Always-on-top (PIN)** — Toggle PIN button to keep settings window above all other windows
- **Monitor selection overlay** — Visual overlay on each monitor for easy designation
- **Crash recovery** — Automatic recovery of hidden windows from abnormal termination
- **Force recovery mode** — `--recover` flag to restore all hidden windows system-wide
- **Persistent configuration** — Settings saved to `config.cfg` and restored on launch

## Requirements

- Windows 11
- Visual Studio 2022 Community (MSVC C++17)
- CMake 3.20+

## Build

### Quick Build (batch files)

```bat
f.bat          &rem Build
e.bat          &rem Run
r.bat          &rem Recovery (force-show hidden windows)
```

### Manual Build (CMake)

```bat
rem 1. Configure (first time only)
cmake -B build -G "Visual Studio 17 2022"

rem 2. Build
cmake --build build --config Release

rem 3. Run
build\Release\KPopDesktop.exe
```

### Build from scratch

```bat
rem Prerequisites:
rem   - Visual Studio 2022 Community with "Desktop development with C++" workload
rem   - CMake 3.20+ (included with VS2022)

rem Clone and build
git clone <repo-url> KPopDesktop
cd KPopDesktop
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release

rem Run
start "" build\Release\KPopDesktop.exe
```

## Recovery

If windows are stuck hidden after a crash:

```bat
rem Option 1: Use recovery batch file
r.bat

rem Option 2: Run with --recover flag (force-shows ALL hidden windows)
build\Release\KPopDesktop.exe --recover
```

## Hotkeys

| Shortcut | Action |
|---|---|
| `Ctrl+Alt+Right` | Switch to next virtual desktop |
| `Ctrl+Alt+Left` | Switch to previous virtual desktop |

## Architecture

```
src/
  main.cpp               Entry point, message loop, hotkey dispatch
  Config.cpp              config.cfg persistence (key=value)
  MonitorHelper.cpp       Multi-monitor enumeration via EnumDisplayMonitors
  OverlayWindow.cpp       Monitor selection overlay (custom-painted popup)
  SettingsWindow.cpp      Main settings UI (Apple-inspired dark theme, GDI)
  WindowStore.cpp         Per-desktop window tracking, SW_HIDE/SW_SHOW
  HotkeyManager.cpp       Global hotkey registration (RegisterHotKey)
  DesktopController.cpp   Desktop switching orchestrator
  OsdWindow.cpp           Layered OSD with fade-out animation

include/
  Config.h, MonitorHelper.h, OverlayWindow.h, SettingsWindow.h,
  WindowStore.h, HotkeyManager.h, DesktopController.h, OsdWindow.h,
  VirtualDesktopAPI.h

resources/
  app.ico                 Application icon (16-256px, multi-size)
  app.rc                  Win32 resource script
```

## How It Works

KPopDesktop achieves per-monitor virtual desktops without using Windows' built-in Virtual Desktop API (which switches all monitors simultaneously). Instead, it tracks windows on the designated monitor and uses `SW_HIDE`/`SW_SHOW` to selectively hide and restore them per virtual desktop. A crash recovery file (`.hidden_windows`) persists hidden window handles to disk, ensuring windows can be restored even after an abnormal termination.

## License

Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
All rights reserved.
