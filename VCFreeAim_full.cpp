// ============================================================
// VCFreeAim - All-in-one source (main.cpp + freeaim.h + README)
// GTA Vice City Mobile 1.09 (AML 1.4.x / FLA 7.6)
// Style matches VCRagdoll source
// ============================================================

/*
===== README (copy this part to README.md later if you want) =====

# VCFreeAim

Free Aim toggle mod for GTA Vice City Mobile 1.09 (AML 1.4.x + FLA 7.6)

## Status
Skeleton / starting point modeled after VCRagdoll source style.

- Toggle free-aim on / off with a button
- Intended to use siteM16 texture from models/hud.txd as crosshair
- 32-bit (armeabi-v7a) only for now

## Requirements
- Unprotected APK: GTA VC 1.09 AML1.4.0 FLA 7.6
- AML loader working

## Build
Use your normal AML / NDK workflow (same as VCRagdoll).

Place the resulting .so into:
Android/data/com.rockstargames.gtavc/mods/
or the unprotected equivalent path.

## What you still need to fill
Search for TODO in this file:

1. IsAimButtonPressed() – real button / touch detection
2. IsPlayerHoldingGun() – correct weapon type check from CPed
3. ToggleFreeAim() – set the real free-aim flags / camera mode
4. DrawCrosshair() – load & draw siteM16 from hud.txd
5. Any missing dlsym symbols for your exact libGTAVC.so

## Log
/storage/emulated/0/Android_unprotected/data/com.rockstargames.gtavc/mods/vcfreeaim_log.txt

## Credits
Structure inspired by VCRagdoll 0.4 source.
Crosshair idea: siteM16 from hud.txd.

===== END README =====
*/

// ===================== freeaim.h content =====================
#pragma once

namespace fa {
// Shared helpers can go here later
}

// ===================== main.cpp content =====================
#include <mod/amlmod.h>
#include <dlfcn.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cmath>

// #include "freeaim.h"   // already included above as namespace

MYMOD(net.vcfreeaim, VCFreeAim, 1.0, ThinkLakorn)

// ===================== Logging =====================
#define LOGFILE "/storage/emulated/0/Android_unprotected/data/com.rockstargames.gtavc/mods/vcfreeaim_log.txt"

static void logf_(const char* fmt, ...) {
    static int lines = 0;
    if (lines > 500) return;
    if (!lines) rename(LOGFILE, LOGFILE ".prev");
    FILE* f = fopen(LOGFILE, lines++ ? "a" : "w");
    if (!f) return;
    va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a);
    fputc('\n', f); fclose(f);
}

#ifdef __arm__   // 32-bit only

// ===================== Game function pointers =====================
static unsigned* gTimeMs = nullptr;
static void* (*FindPlayerPed)() = nullptr;

static void (*oProcessControl)(void* ped) = nullptr;
static void (*oDrawHud)() = nullptr;

// ===================== Runtime state =====================
static bool freeAimActive = false;
static bool lastButtonState = false;
static unsigned lastToggleTime = 0;

static float crosshairSize = 48.0f;
static int   crosshairAlpha = 200;
static bool  onlyWhenGun = true;

// ===================== Helpers =====================
template <class T>
static T& field(void* o, int off) {
    return *(T*)((char*)o + off);
}

// TODO: Replace with real check from CPed weapon slot
static bool IsPlayerHoldingGun(void* ped) {
    if (!ped) return false;
    // Example (MUST verify in IDA/Ghidra):
    // int weaponType = field<int>(ped, 0x5xx);
    // return (weaponType >= 22 && weaponType <= 32);
    return true; // temporary
}

// TODO: Implement real aim / touch button detection
static bool IsAimButtonPressed() {
    // 1. Hook game aim button
    // 2. AML touch / virtual button
    // 3. CPad
    return false;
}

// ===================== Core =====================
static void ToggleFreeAim(void* ped) {
    if (!ped) return;

    freeAimActive = !freeAimActive;
    logf_("t=%u FreeAim toggled -> %s", *gTimeMs, freeAimActive ? "ON" : "OFF");

    // TODO: Apply real free-aim state
    // - Set bit in CPed flags
    // - Force CCamera mode
    // - Dummy target / disable lock-on
}

static void hProcessControl(void* ped) {
    if (ped && ped == FindPlayerPed()) {
        bool pressed = IsAimButtonPressed();

        if (pressed && !lastButtonState) {
            if (*gTimeMs - lastToggleTime > 250) {
                if (!onlyWhenGun || IsPlayerHoldingGun(ped)) {
                    ToggleFreeAim(ped);
                    lastToggleTime = *gTimeMs;
                }
            }
        }
        lastButtonState = pressed;

        if (freeAimActive) {
            // TODO: force camera / ped flags every frame
        }
    }

    if (oProcessControl)
        oProcessControl(ped);
}

static void hDrawHud() {
    if (oDrawHud) oDrawHud();

    if (!freeAimActive) return;

    // TODO: Draw siteM16 from models/hud.txd
    // static CSprite2d site;
    // if (!site.m_pTexture) site.SetTexture("siteM16");
    // float x = screenWidth * 0.5f - crosshairSize * 0.5f;
    // float y = screenHeight * 0.5f - crosshairSize * 0.5f;
    // site.Draw(x, y, crosshairSize, crosshairSize, CRGBA(255,255,255,crosshairAlpha));
}

// ===================== Entry point =====================
ON_MOD_LOAD()
{
#ifdef __arm__
    void* g = dlopen("libGTAVC.so", RTLD_NOW);
    if (!g) {
        logf_("libGTAVC.so not found");
        return;
    }

    gTimeMs       = (unsigned*)dlsym(g, "_ZN6CTimer22m_snTimeInMillisecondsE");
    FindPlayerPed = (void*(*)())dlsym(g, "_Z13FindPlayerPedv");

    void* control = dlsym(g, "_ZN4CPed14ProcessControlEv");

    // Optional:
    // void* drawHud = dlsym(g, "....");

    if (!gTimeMs || !FindPlayerPed || !control) {
        logf_("required symbols missing – check libGTAVC.so");
        return;
    }

    aml->Hook(control, (void*)hProcessControl, (void**)&oProcessControl);

    // if (drawHud) aml->Hook(drawHud, (void*)hDrawHud, (void**)&oDrawHud);

    logf_("VCFreeAim 1.0 loaded (skeleton)");
#else
    logf_("64-bit is not supported yet");
#endif
}

#endif // __arm__
