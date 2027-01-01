#pragma once
#include <windows.h>
#include <stdint.h>
#include <cstdio>
#include <cstring>

void InstallHooks(); void EnsureTexHook(); void EnsureAepsHook(); void ApplyTod();
#ifndef BOOSTY_TORCH_UNLOCKED
#define BOOSTY_TORCH_UNLOCKED 0
#endif

static volatile bool g_OvOpen = false;
static int g_OvSel = 0;
static bool g_CatOpen[4] = { true, true, true, true };
static DWORD g_SaveFlashUntil = 0;


inline void OvRect(void* q, float x, float y, float w, float h, uint32_t col) {
    void* wt = (!IsBadReadPtr((void*)0x00973840, 4) && *(uintptr_t*)0x00973840) ? *(void**)0x00973840 : 0;
    memset(q, 0, 100);
    float* f = (float*)q; uint32_t* u = (uint32_t*)q;
    *(float*)((uintptr_t)q + 0x50) = 0.0f;
    *(void**)((uintptr_t)q + 0x54) = wt;
    *(uint32_t*)((uintptr_t)q + 0x58) = 2;
    f[0]=x;   f[1]=y;   u[4]=col;
    f[5]=x+w; f[6]=y;   u[9]=col;
    f[10]=x;  f[11]=y+h;u[14]=col;
    f[15]=x+w;f[16]=y+h;u[19]=col;
    ((void(__cdecl*)(void*))0x0077AFE0)(q);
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
        for (int row = 0; row < 7; ++row) {
            int run = 0;
            for (int colIdx = 0; colIdx <= 5; ++colIdx) {
                bool on = (colIdx < 5) && ((g[colIdx] & (1 << row)) != 0);
                if (on) { run++; }
                else if (run > 0) {
                    OvRect(q, x + (colIdx - run) * sc, y + row * sc, run * sc, sc, col);
                    run = 0;
                }
            }
        }
    }
}
inline void UpdateOverlayInput() { static bool wasF1 = false; bool f1 = ((GetAsyncKeyState(VK_F1) & 0x8000) != 0) || ((GetAsyncKeyState(VK_INSERT) & 0x8000) != 0); if (f1 && !wasF1) { g_OvOpen = !g_OvOpen; if (g_OvOpen) { InstallHooks(); ReleaseCapture(); ShowCursor(TRUE); } else { ShowCursor(FALSE); } } wasF1 = f1; }
inline void RenderDebugOverlay() {
    if (!g_OvOpen) return;
    SetCursor(LoadCursor(NULL, IDC_ARROW));

    struct Item { int type; int cat; int id; char txt[64]; };
    Item items[24]; int n = 0; auto addOptBool = [&](int c, int id, const char* fmt, bool bval) { if (!g_CatOpen[c]) return; items[n].type = 1; items[n].cat = c; items[n].id = id; sprintf(items[n].txt, fmt, bval ? "ON" : "OFF"); n++; };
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
    addOptBool(0, 1, "  Combat & Speed: %s", g_CombatActive);
    addOpt(0, 2, "  Enemy & Boss Damage: %.2fx", g_EnemyDmg);
    addOpt(0, 3, "  Enemy & Boss Aggro: %.2fx", g_Aggro);

    addCat(1, "MOVEMENT & HEROES");
    addOpt(1, 4, "  Spider-Man Speed: %.2fx", g_SpideySpeed);
#if BOOSTY_TORCH_UNLOCKED
    addOptBool(1, 5, "  Johnny Storm Boost: %s", g_TorchBoost);
    addOpt(1, 6, "  Johnny Storm Speed: %.2fx", g_TorchSpeed);
#endif

    addCat(2, "WINTER & WEATHER");
    addOptBool(2, 7, "  Winter City Cover: %s", g_WinterCity);
    addOptBool(2, 8, "  3D Snowfall: %s", g_Snow);
    addOpt(2, 9, "  Snow Wind Force: %.2fx", g_Wind);
    addOpt(2, 10, "  Snow Flakes: %.0f", (float)g_SnowCount);
    addOpt(2, 11, "  Time of Day (0..3 / -1 Auto): %.0f", (float)g_LockTod);

    addCat(3, "GRAPHICS & SYSTEM");
    addOptBool(3, 12, "  HD Graphics (AF 16x): %s", g_Af16xEnabled); addOptBool(3, 15, "  Disable Tutorial Hints: %s", g_NoHints);
    addOptBool(3, 13, "  Free Cam (IJKL+UO): %s", g_FreeCam);
    addOpt(3, 14, "  [ Save Settings to INI ]", 0.f);

    if (g_OvSel >= n) g_OvSel = n - 1;
    if (g_OvSel < 0) g_OvSel = 0;

    static DWORD lastKeyMs = 0; DWORD now = GetTickCount();
    if (now - lastKeyMs > 130) {
        bool up = (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
        bool dn = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
        bool lt = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
        bool rt = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
        bool ok = ((GetAsyncKeyState(VK_RETURN) & 0x8000) != 0) || ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0); static DWORD g_ltStart=0, g_rtStart=0; static bool g_ltWas=false, g_rtWas=false; if (lt && !g_ltWas) g_ltStart = now; if (rt && !g_rtWas) g_rtStart = now; float stepMult = 1.0f; if (lt || rt) { DWORD held = now - (lt ? g_ltStart : g_rtStart); if (held > 1000) stepMult = 100.0f; else if (held > 600) stepMult = 30.0f; else if (held > 300) stepMult = 10.0f; else if (held > 100) stepMult = 3.0f; } g_ltWas = lt; g_rtWas = rt; float stp = 0.01f * stepMult; int ssc = (int)(50.0f * stepMult);
        if (up) { g_OvSel = (g_OvSel + n - 1) % n; lastKeyMs = now; }
        else if (dn) { g_OvSel = (g_OvSel + 1) % n; lastKeyMs = now; }
        else if (ok || lt || rt) {
            lastKeyMs = now; Item& it = items[g_OvSel];
            if (it.type == 0 && ok) g_CatOpen[it.cat] = !g_CatOpen[it.cat];
            else if (it.id == 1 && ok) { g_CombatActive = !g_CombatActive; InstallHooks(); }
            else if (it.id == 2) { g_EnemyDmg += (rt ? stp : (lt ? -stp : 0.f)); if (g_EnemyDmg < 1.f) g_EnemyDmg = 1.f; if (g_EnemyDmg > 5.f) g_EnemyDmg = 5.f; InstallHooks(); }
            else if (it.id == 3) { g_Aggro += (rt ? stp : (lt ? -stp : 0.f)); if (g_Aggro < 1.f) g_Aggro = 1.f; if (g_Aggro > 10.f) g_Aggro = 10.f; InstallHooks(); }
            else if (it.id == 4) { g_SpideySpeed += (rt ? stp : (lt ? -stp : 0.f)); if (g_SpideySpeed < 1.f) g_SpideySpeed = 1.f; if (g_SpideySpeed > 5.f) g_SpideySpeed = 5.f; InstallHooks(); }
#if BOOSTY_TORCH_UNLOCKED
            else if (it.id == 5 && ok) { g_TorchBoost = !g_TorchBoost; g_StormActor = 0; InstallHooks(); }
            else if (it.id == 6) { g_TorchSpeed += (rt ? stp : (lt ? -stp : 0.f)); if (g_TorchSpeed < 1.f) g_TorchSpeed = 1.f; if (g_TorchSpeed > 10.f) g_TorchSpeed = 10.f; InstallHooks(); }
#endif
            else if (it.id == 7 && ok) { g_WinterCity = !g_WinterCity; EnsureTexHook(); }
            else if (it.id == 8 && ok) { g_Snow = !g_Snow; g_SnowInit = false; EnsureAepsHook(); }
            else if (it.id == 9) { g_Wind += (rt ? stp : (lt ? -stp : 0.f)); if (g_Wind < 0.f) g_Wind = 0.f; if (g_Wind > 3.f) g_Wind = 3.f; }
            else if (it.id == 10) { g_SnowCount += (rt ? ssc : (lt ? -ssc : 0)); if (g_SnowCount < 400) g_SnowCount = 400; if (g_SnowCount > 4500) g_SnowCount = 4500; }
            else if (it.id == 11) { g_LockTod += (rt ? 1 : (lt ? -1 : 0)); if (g_LockTod > 3) g_LockTod = -1; if (g_LockTod < -1) g_LockTod = 3; ApplyTod(); }
            else if (it.id == 12 && ok) g_Af16xEnabled = !g_Af16xEnabled; else if (it.id == 15 && ok) g_NoHints = !g_NoHints;
            else if (it.id == 13 && ok) { g_FreeCam = !g_FreeCam; InstallHooks(); }
            else if (it.id == 14 && ok) { SaveIni(); g_SaveFlashUntil = GetTickCount() + 2000; }
        }
    }

    uint8_t q[112];
    float boxH = 44.0f + n * 22.0f;
    OvRect(q, 24.0f, 24.0f, 430.0f, boxH, 0xD8101626u);
    OvRect(q, 24.0f, 24.0f, 430.0f, 28.0f, 0xF01C2C4Eu);
    OvText(q, 34.0f, 32.0f, 1.5f, 0xFF70D8FFu, "HARDCORE WINTER EDITION (F1)");
    for (int i = 0; i < n; ++i) {
        float y = 58.0f + i * 22.0f;
        if (i == g_OvSel) OvRect(q, 28.0f, y - 2.0f, 422.0f, 20.0f, 0xC02A4B8Du);
        char line[80]; if (items[i].id == 14 && GetTickCount() < g_SaveFlashUntil) { strcpy(line, "  [ SAVED! ] -> HardcoreMod.ini"); } else { strncpy(line, items[i].txt, 79); line[79] = 0; }


        auto isActive = [&](int id) -> bool { switch(id) { case 1: return g_CombatActive; case 5: return g_TorchBoost; case 7: return g_WinterCity; case 8: return g_Snow; case 12: return g_Af16xEnabled; case 13: return g_FreeCam; case 15: return g_NoHints; default: return false; } }; uint32_t col; if (items[i].type == 0) col = 0xFFFFD25Au; else if (i == g_OvSel) col = 0xFFFFFFFFu; else if (items[i].id == 14) col = 0xFFD8E6FFu; else if (items[i].id >= 2 && items[i].id <= 11) col = 0xFFD8E6FFu; else if (isActive(items[i].id)) col = 0xFF7CFF7Cu; else col = 0xFF808080u;
        OvText(q, 36.0f, y + 3.0f, 1.4f, col, line);
    }
    
}