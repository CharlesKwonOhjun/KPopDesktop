// KPopDesktop - Per-Monitor Virtual Desktop Manager for Windows 11
// Copyright (c) 2026 Charles KWON (KWON OhJun) <charleskwonohjun@gmail.com>
// All rights reserved.

#pragma once
#include <windows.h>
#include <objbase.h>

// Windows 11 undocumented COM interfaces for Virtual Desktop
// GUIDs change per build - we use runtime detection

// IVirtualDesktop
MIDL_INTERFACE("536D3495-B208-4CC9-AE26-DE8111275BF8")
IVirtualDesktop : public IUnknown {
public:
    virtual HRESULT STDMETHODCALLTYPE IsViewVisible(IUnknown* pView, BOOL* pfVisible) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetID(GUID* pGuid) = 0;
};

// IVirtualDesktopManager (public, documented)
// CLSID: {AA509086-5CA9-4C25-8F95-589D3C07B48A}
// IID:   {A5CD92FF-29BE-454C-8D04-D82879FB3F1B}
static const CLSID CLSID_VirtualDesktopManager = {
    0xAA509086, 0x5CA9, 0x4C25,
    {0x8F, 0x95, 0x58, 0x9D, 0x3C, 0x07, 0xB4, 0x8A}
};

// IVirtualDesktopManagerInternal GUIDs per build
struct BuildGUIDs {
    DWORD buildMin;
    DWORD buildMax;
    IID   iidManagerInternal;
};

// Known GUID sets for IVirtualDesktopManagerInternal
// Build 22000 (21H2)
static const IID IID_IVirtualDesktopManagerInternal_22000 = {
    0xB2F925B9, 0x5A0F, 0x4D2E,
    {0x9F, 0x4D, 0x2B, 0x14, 0x07, 0xF2, 0x5E, 0x61}
};

// Build 22621-22631 (22H2/23H2)
static const IID IID_IVirtualDesktopManagerInternal_22621 = {
    0xA3175F2D, 0x239C, 0x4BD2,
    {0x8A, 0xA0, 0xEE, 0xBA, 0x83, 0x6B, 0x65, 0x23}
};

// Build 26100+ (24H2)
static const IID IID_IVirtualDesktopManagerInternal_26100 = {
    0x53F5CA0B, 0x158F, 0x4124,
    {0x90, 0x0C, 0x05, 0x7E, 0x7A, 0xC0, 0x6F, 0xBE}
};

// CLSID for ImmersiveShell (to get internal interfaces)
static const CLSID CLSID_ImmersiveShell = {
    0xC2F03A33, 0x21F5, 0x47FA,
    {0xB4, 0xBB, 0x15, 0x63, 0x62, 0xA2, 0xF2, 0x39}
};

// IServiceProvider IID
static const IID IID_IServiceProvider_VS = {
    0x6D5140C1, 0x7436, 0x11CE,
    {0x80, 0x34, 0x00, 0xAA, 0x00, 0x60, 0x09, 0xFA}
};

// IVirtualDesktopManagerInternal abstract interface
// NOTE: vtable layout differs per build, we use a minimal subset
MIDL_INTERFACE("00000000-0000-0000-0000-000000000000")
IVirtualDesktopManagerInternal : public IUnknown {
public:
    virtual HRESULT STDMETHODCALLTYPE GetCount(UINT* pCount) = 0;
};
