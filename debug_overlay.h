#pragma once
#include <windows.h>
#include <stdint.h>
#include <cstdio>
#include <cstring>

void InstallHooks(); void EnsureTexHook(); void EnsureAepsHook(); void ApplyTod();
#ifndef BOOSTY_TORCH_UNLOCKED
#define BOOSTY_TORCH_UNLOCKED 0
#endif

static bool g_OvOpen = false;
static int g_OvSel = 0;
static bool g_CatOpen[4] = { true, true, true, true };
static bool g_Af16xEnabled = true;

struct OvVtx { float x, y, z, rhw; uint32_t col; };
inline void OvRect(void* devPtr, float x, float y, float w, float h, uint32_t col) {
    uintptr_t dev = (uintptr_t)devPtr; if (!dev) return;
    uintptr_t vt = *(uintptr_t*)dev;
    OvVtx v[4] = { {x,y,0.f,1.f,col}, {x+w,y,0.f,1.f,col}, {x,y+h,0.f,1.f,col}, {x+w,y+h,0.f,1.f,col} };
    ((HRESULT(__stdcall*)(uintptr_t,DWORD,void*))(*(uintptr_t*)(vt+0x104)))(dev, 0, 0);
    ((HRESULT(__stdcall*)(uintptr_t,void*))(*(uintptr_t*)(vt+0x170)))(dev, 0);
    ((HRESULT(__stdcall*)(uintptr_t,void*))(*(uintptr_t*)(vt+0x1AC)))(dev, 0);
    ((HRESULT(__stdcall*)(uintptr_t,DWORD))(*(uintptr_t*)(vt+0x164)))(dev, 0x44);
    ((HRESULT(__stdcall*)(uintptr_t,DWORD,UINT,const void*,UINT))(*(uintptr_t*)(vt+0x14C)))(dev, 5, 2, v, sizeof(OvVtx));
}
static const uint8_t OV_FONT[64][5] = {
    {0,0,0,0,0},{0,0,95,0,0},{0,7,0,7,0},{20,127,20,127,20},{36,42,127,42,18},{35,19,8,100,98},{54,73,85,34,80},{0,5,3,0,0},
    {0,28,34,65,0},{0,65,34,28,0},{20,8,62,8,20},{8,8,62,8,8},{0,80,48,0,0},{8,8,8,8,8},{0,96,96,0,0},{32,16,8,4,2},
    {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},{24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
    {54,73,73,73,54},{6,73,73,41,30},{0,54,54,0,0},{0,86,54,0,0},{8,20,34,65,0},{20,20,20,20,20},{0,65,34,20,8},{2,1,81,9,6},
    {50,73,121,65,62},{126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},
    {127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},
    {127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},{63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},
    {99,20,8,20,99},{7,8,112,8,7},{97,81,73,69,67},{0,127,65,65,0},{2,4,8,16,32},{0,65,65,127,0},{4,2,1,2,4},{64,64,64,64,64}
};

inline void OvText(void* q, float x, float y, float sc, uint32_t col, const char* s) {
    for (; *s; ++s, x += 6.0f * sc) {
        char c = *s;
        if (c >= 'a' && c <= 'z') c -= 32;
        if (c < 32 || c > 95) continue;
        const uint8_t* g = OV_FONT[c - 32];
        for (int colIdx = 0; colIdx < 5; ++colIdx) {
            uint8_t bits = g[colIdx];
            if (!bits) continue;
            for (int row = 0; row < 7; ++row) {
                if (bits & (1 << row)) OvRect(q, x + colIdx * sc, y + row * sc, sc, sc, col);
            }
        }
    }
}
inline void UpdateOverlayInput() { static bool wasF1 = false; bool f1 = ((GetAsyncKeyState(VK_F1) & 0x8000) != 0) || ((GetAsyncKeyState(VK_INSERT) & 0x8000) != 0); if (f1 && !wasF1) { g_OvOpen = !g_OvOpen; if (g_OvOpen) InstallHooks(); } wasF1 = f1; }
inline void RenderDebugOverlay() {
    static bool wasF1 = false;
    bool f1 = ((GetAsyncKeyState(VK_F1) & 0x8000) != 0) || ((GetAsyncKeyState(VK_INSERT) & 0x8000) != 0);
    if (f1 && !wasF1) { g_OvOpen = !g_OvOpen; if (g_OvOpen) InstallHooks(); }
    wasF1 = f1;
    if (!g_OvOpen) return;

    struct Item { int type; int cat; int id; char txt[64]; };
    Item items[24]; int n = 0;
    auto addCat = [&](int c, const char* title) {
        items[n].type = 0; items[n].cat = c; items[n].id = 0;
        sprintf(items[n].txt, "%s %s", g_CatOpen[c] ? "[-]" : "[+]", title); n++;
    };
    auto addOpt = [&](int c, int id, const char* fmt, float val = 0.f) {
        if (!g_CatOpen[c]) return;
        items[n].type = 1; items[n].cat = c; items[n].id = id;
        sprintf(items[n].txt, fmt, val); n++;
    };

    addCat(0, "HARDCORE COMBAT");
    addOpt(0, 1, "  Combat & Speed: %s", g_CombatActive ? 1.f : 0.f);
    addOpt(0, 2, "  Enemy & Boss Damage: %.2fx", g_EnemyDmg);
    addOpt(0, 3, "  Enemy & Boss Aggro: %.2fx", g_Aggro);

    addCat(1, "MOVEMENT & HEROES");
    addOpt(1, 4, "  Spider-Man Speed: %.2fx", g_SpideySpeed);
#if BOOSTY_TORCH_UNLOCKED
    addOpt(1, 5, "  Johnny Storm Boost: %s", g_TorchBoost ? 1.f : 0.f);
    addOpt(1, 6, "  Johnny Storm Speed: %.2fx", g_TorchSpeed);
#endif

    addCat(2, "WINTER & WEATHER");
    addOpt(2, 7, "  Winter City Cover: %s", g_WinterCity ? 1.f : 0.f);
    addOpt(2, 8, "  3D Snowfall: %s", g_Snow ? 1.f : 0.f);
    addOpt(2, 9, "  Snow Wind Force: %.2fx", g_Wind);
    addOpt(2, 10, "  Snow Flakes: %.0f", (float)g_SnowCount);
    addOpt(2, 11, "  Time of Day (0..3 / -1 Auto): %.0f", (float)g_LockTod);

    addCat(3, "GRAPHICS & SYSTEM");
    addOpt(3, 12, "  HD Graphics (AF 16x): %s", g_Af16xEnabled ? 1.f : 0.f);
    addOpt(3, 13, "  Free Cam (IJKL+UO): %s", g_FreeCam ? 1.f : 0.f);
    addOpt(3, 14, "  [ Save Settings to INI ]", 0.f);

    if (g_OvSel >= n) g_OvSel = n - 1;
    if (g_OvSel < 0) g_OvSel = 0;

    static DWORD lastKeyMs = 0; DWORD now = GetTickCount();
    if (now - lastKeyMs > 130) {
        bool up = (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
        bool dn = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
        bool lt = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
        bool rt = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
        bool ok = ((GetAsyncKeyState(VK_RETURN) & 0x8000) != 0) || ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0);
        if (up) { g_OvSel = (g_OvSel + n - 1) % n; lastKeyMs = now; }
        else if (dn) { g_OvSel = (g_OvSel + 1) % n; lastKeyMs = now; }
        else if (ok || lt || rt) {
            lastKeyMs = now; Item& it = items[g_OvSel];
            if (it.type == 0 && ok) g_CatOpen[it.cat] = !g_CatOpen[it.cat];
            else if (it.id == 1 && ok) { g_CombatActive = !g_CombatActive; InstallHooks(); }
            else if (it.id == 2) { g_EnemyDmg += (rt ? 0.25f : (lt ? -0.25f : 0.f)); if (g_EnemyDmg < 1.f) g_EnemyDmg = 1.f; if (g_EnemyDmg > 5.f) g_EnemyDmg = 5.f; InstallHooks(); }
            else if (it.id == 3) { g_Aggro += (rt ? 0.25f : (lt ? -0.25f : 0.f)); if (g_Aggro < 1.f) g_Aggro = 1.f; if (g_Aggro > 10.f) g_Aggro = 10.f; InstallHooks(); }
            else if (it.id == 4) { g_SpideySpeed += (rt ? 0.15f : (lt ? -0.15f : 0.f)); if (g_SpideySpeed < 1.f) g_SpideySpeed = 1.f; if (g_SpideySpeed > 5.f) g_SpideySpeed = 5.f; InstallHooks(); }
#if BOOSTY_TORCH_UNLOCKED
            else if (it.id == 5 && ok) { g_TorchBoost = !g_TorchBoost; g_StormActor = 0; InstallHooks(); }
            else if (it.id == 6) { g_TorchSpeed += (rt ? 0.25f : (lt ? -0.25f : 0.f)); if (g_TorchSpeed < 1.f) g_TorchSpeed = 1.f; if (g_TorchSpeed > 10.f) g_TorchSpeed = 10.f; InstallHooks(); }
#endif
            else if (it.id == 7 && ok) { g_WinterCity = !g_WinterCity; EnsureTexHook(); }
            else if (it.id == 8 && ok) { g_Snow = !g_Snow; g_SnowInit = false; EnsureAepsHook(); }
            else if (it.id == 9) { g_Wind += (rt ? 0.20f : (lt ? -0.20f : 0.f)); if (g_Wind < 0.f) g_Wind = 0.f; if (g_Wind > 3.f) g_Wind = 3.f; }
            else if (it.id == 10) { g_SnowCount += (rt ? 300 : (lt ? -300 : 0)); if (g_SnowCount < 400) g_SnowCount = 400; if (g_SnowCount > 4500) g_SnowCount = 4500; }
            else if (it.id == 11) { g_LockTod += (rt ? 1 : (lt ? -1 : 0)); if (g_LockTod > 3) g_LockTod = -1; if (g_LockTod < -1) g_LockTod = 3; ApplyTod(); }
            else if (it.id == 12 && ok) g_Af16xEnabled = !g_Af16xEnabled;
            else if (it.id == 13 && ok) { g_FreeCam = !g_FreeCam; InstallHooks(); }
            else if (it.id == 14 && ok) SaveIni();
        }
    }

    uintptr_t dev = (!IsBadReadPtr((void*)0x00971F94,4)) ? *(uintptr_t*)0x00971F94 : 0; if (!dev) return; void* q = (void*)dev; uintptr_t vt = *(uintptr_t*)dev; uintptr_t sb = 0; ((HRESULT(__stdcall*)(uintptr_t,DWORD,uintptr_t*))(*(uintptr_t*)(vt+0xEC)))(dev, 1, &sb); ((HRESULT(__stdcall*)(uintptr_t,DWORD,DWORD))(*(uintptr_t*)(vt+0xE4)))(dev, 7, 0); ((HRESULT(__stdcall*)(uintptr_t,DWORD,DWORD))(*(uintptr_t*)(vt+0xE4)))(dev, 27, 1); ((HRESULT(__stdcall*)(uintptr_t,DWORD,DWORD))(*(uintptr_t*)(vt+0xE4)))(dev, 19, 5); ((HRESULT(__stdcall*)(uintptr_t,DWORD,DWORD))(*(uintptr_t*)(vt+0xE4)))(dev, 20, 6);
    float boxH = 44.0f + n * 22.0f;
    OvRect(q, 24.0f, 24.0f, 430.0f, boxH, 0xD8101626u);
    OvRect(q, 24.0f, 24.0f, 430.0f, 28.0f, 0xF01C2C4Eu);
    OvText(q, 34.0f, 32.0f, 1.5f, 0xFF70D8FFu, "HARDCORE WINTER EDITION (F1)");
    for (int i = 0; i < n; ++i) {
        float y = 58.0f + i * 22.0f;
        if (i == g_OvSel) OvRect(q, 28.0f, y - 2.0f, 422.0f, 20.0f, 0xC02A4B8Du);
        char line[80]; strncpy(line, items[i].txt, 79); line[79] = 0;
        char* pBool = strstr(line, ": 1"); if (pBool && items[i].id != 11 && items[i].id != 10) strcpy(pBool, ": ON");
        char* pZero = strstr(line, ": 0"); if (pZero && items[i].id != 11 && items[i].id != 10) strcpy(pZero, ": OFF");
        uint32_t col = (items[i].type == 0) ? 0xFFFFD25Au : ((i == g_OvSel) ? 0xFFFFFFFFu : 0xFFD8E6FFu);
        OvText(q, 36.0f, y + 3.0f, 1.4f, col, line);
    }
    
}