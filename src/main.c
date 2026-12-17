/*
 * Soul Blazer — desktop host shim.
 *
 * Identity and hooks, nothing else. The host itself is the framework's
 * (snesrecomp/runner/src/desktop/host_main.h): the pre-boot launcher, ROM
 * resolution and digest checks, config.ini and keybinds.ini, the window and
 * the SDL / OpenGL presenters, audio, gamepads, the in-game save-state
 * browser and rewind filmstrip, the OSD, the pacing clock, crash handlers and
 * the post-mortem report, mod packages, Generate & rebuild, and the netplay
 * barrier when the project is built with it. A fix there reaches this
 * project on a submodule pull; nothing in this file needs to change for it.
 *
 * This file used to BE the host -- a ~700-line copy made at scaffold time --
 * so every project scaffolded before a fix kept the bug. Two ports of the
 * same game, a week apart, had different hosts.
 *
 * Nothing here ever ships a ROM. The player supplies one; the host makes
 * that easy (launcher, then positional argument, then a copy beside the
 * executable, then the rom.cfg cache, then a file picker) and checks what it
 * is handed against the digests in rom_identity.txt.
 *
 * Grow this file only with what is specific to THIS title: a custom
 * presenter (prepare_frame / draw_frame), an SPC player, a pacing rule
 * (keep_pacing_debt), a Mods provider. See SnesDesktopHostGame for the
 * complete list of hooks and what each is for.
 */

#include "host_main.h"
#include "game_rtl.h"
#include "common_rtl.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "snesrecomp_rom_identity.h"  /* generated from rom_identity.txt */

#ifndef __ANDROID__
#define SDL_MAIN_HANDLED 1
#endif
#include "desktop/sdl_compat.h"
#ifdef __ANDROID__
/* SDLActivity loads libmain.so and dlsyms its SDL_main. */
#define main SDL_main
#endif

#ifndef SNES_GAME_VERSION
#define SNES_GAME_VERSION "dev"
#endif

#include "snes/ppu.h"
#include "snes/ws_shadow.h"
#include "snes/interp_bridge.h"
#include "snes/msu1.h"
#include "desktop/config.h"
#include "desktop/display_aspect.h"
#include "sb_menu.h"
#include "recomp_launcher.h"
static inline int PW(int a) { return g_ram[a] | (g_ram[a + 1] << 8); }
static inline int PB(int a) { return g_ram[a]; }
static int g_wsL, g_wsR;

/* ---- MSU-1 music (native port of Conn's Soul Blazer MSU-1 patch logic; the patch ROM itself is not used) ----
 * The pack tracks are sb_msu1-<N>.pcm where N is the song id in $002A (with the patch's variants for
 * souls/leo/boss). The original SPC commands still run; when a PCM track loads, SPC port 0 is zeroed
 * so the SPC music does not play underneath. Without PCM files nothing changes (SPC music plays). */
static int g_msuState, g_msuVol, g_msuFlag, g_msuSilence;
static int SbMsuOn(void) { return msu1_enabled() && msu1_read(0x2002) == 0x53; }
static void SbMsuSelect(CpuState *cpu, uint32_t pc)
{
    (void)cpu; (void)pc;
    if (!SbMsuOn()) return;
    int t = PB(0x2A), c = PB(0x29);
    if (t == 0xED) { msu1_write(0x2007, 0); return; }
    if (t == 0xEF) t = (c == 0xCA) ? 0xF1 : 0xEF;
    else if (t == 0xC6) t = (c == 0x6C) ? 0xC7 : 0xC6;
    else if (t == 0xD2) t = (c == 0xE8) ? 0xD3 : 0xD2;
    msu1_write(0x2006, 0); msu1_write(0x2004, (uint8_t)t); msu1_write(0x2005, 0);
    g_msuState = 1; g_msuFlag = 0;
    g_msuSilence = (msu1_read(0x2000) & 0x08) ? 0 : 1;
}
static void SbMsuNmi(CpuState *cpu, uint32_t pc)
{
    (void)cpu; (void)pc;
    if (!SbMsuOn() || g_msuState == 0) return;
    if (g_msuState == 0x10) {
        if (g_msuVol >= 0x10 && g_msuVol - 3 >= 0x10) { g_msuVol -= 3; msu1_write(0x2006, (uint8_t)g_msuVol); return; }
        msu1_write(0x2006, 0); g_msuVol = 0; g_msuState = 0; g_msuFlag = 1; return;
    }
    if (msu1_read(0x2000) & 0x40) return;               /* track still loading */
    g_msuState = 0;
    if (msu1_read(0x2000) & 0x08) return;               /* track missing: SPC music keeps playing */
    if (g_msuSilence) { WriteReg(0x2140, 0); g_msuSilence = 0; }
}
static void SbMsuFade(CpuState *cpu, uint32_t pc)
{
    (void)pc; (void)cpu;
    if (!SbMsuOn()) return;
    g_msuState = 0x10; g_msuVol = 0xFF;
    interp_bridge_pre_opcode_redirect(0x00ACBB);   /* skip the original SPC fade command */
}
static void SbMsuBossBug(CpuState *cpu, uint32_t pc)
{
    (void)pc;
    if (!SbMsuOn() || g_msuFlag != 1) return;
    g_msuFlag = 0; cpu->A &= 0xFF00;
    interp_bridge_pre_opcode_redirect(0x00ACC6);
}
static void SbMsuPauseStart(CpuState *cpu, uint32_t pc)
{
    (void)cpu; (void)pc;
    if (!SbMsuOn()) return;
    msu1_write(0x2007, 0); interp_bridge_pre_opcode_redirect(0x04F588);
}
static void SbMsuPauseEnd(CpuState *cpu, uint32_t pc)
{
    (void)cpu; (void)pc;
    if (!SbMsuOn()) return;
    if (g_msuState == 0) msu1_write(0x2007, 3);
    interp_bridge_pre_opcode_redirect(0x04F5CC);
}
void SbMsu_OnStateLoaded(void)
{
    /* a loaded state restores the SPC song but not the host-side MSU-1 stream: restart it for the restored song */
    if (!SbMsuOn()) return;
    msu1_write(0x2007, 0);
    g_msuState = 0; g_msuFlag = 0; g_msuSilence = 0;
    if (PB(0x2A) != 0 && PB(0x2A) != 0xED) SbMsuSelect(NULL, 0);
}
static bool SbMsuResolve(void *ctx, const char *base, uint16_t track, char *path, size_t cap)
{
    (void)ctx;
    char dir[600]; strncpy(dir, base, sizeof dir - 1); dir[sizeof dir - 1] = 0;
    char *sl = strrchr(dir, '/'); char *bs = strrchr(dir, '\\'); if (bs > sl) sl = bs;
    if (sl) *sl = 0; else strcpy(dir, ".");
    const char *fmt[] = { "%s/sb_msu1-%u.pcm", "%s/msu1/sb_msu1-%u.pcm", "%s/MSU1/sb_msu1-%u.pcm", "%s-%u.pcm", "./sb_msu1-%.0s%u.pcm", "./msu1/sb_msu1-%.0s%u.pcm" };
    for (int i = 0; i < 6; i++) {
        if (i >= 4) snprintf(path, cap, fmt[i], "", (unsigned)track);
        else snprintf(path, cap, fmt[i], i == 3 ? base : dir, (unsigned)track);
        FILE *f = fopen(path, "rb"); if (f) { fclose(f); return true; }
    }
    return false;
}
/* Controls: in menus and dialogue A is interact/confirm and B is cancel (the game has them the other way
 * round); in free play B stays the sword and A stays interact. Pad bits: B=0x001, A=0x100. */
static int SbTextBoxOpen(void)
{
    if (!g_ppu) return 0;
    const uint16_t *m = g_ppu->vram + PPU_bgTilemapAdr(g_ppu, 2);
    int c = 0, v0 = m[27 * 32];
    for (int i = 8 * 32; i < 28 * 32; i++) if (m[i] != v0) c++;
    return c > 24;
}
static uint32_t SoulBlazerExtraInputs(uint32_t human)
{
    static int prev, hold;
    int swap = 0;
    if (g_ppu) {
        int gameplay = (g_ppu->screenEnabled[0] & 0x10) != 0;
        swap = SbMenu_SwapAB() && (!gameplay || SbTextBoxOpen());
    }
    if (swap != prev) { prev = swap; hold = 1; }          /* no phantom press while A/B are still down */
    if (hold) { if (human & 0x101) return 0x80000000u | (human & ~0x101u); hold = 0; }
    if (swap) {
        uint32_t a = (human & 0x100) ? 1 : 0, b = (human & 1) ? 0x100 : 0;
        return 0x80000000u | ((human & ~0x101u) | a | b);
    }
    return 0;
}
static int g_wsSpan, g_wsGp, g_wsEdge, g_textBusy, g_textRun;
static int SoulBlazerWantTurbo(void) { return g_textBusy; }
/* Left/right margin split for a camera position: keep the hero centred, never show past the map edge. */
static void SbMargins(int cam, int mapw, int span, int *pl, int *pr)
{
    int al = cam, ar = mapw - (cam + 256), l, r;
    if (al < 0) al = 0;
    if (ar < 0) ar = 0;
    int d = span / 2 + 8;                 /* the hero sits ~8 px left of the screen centre */
    l = d < al ? d : al; r = span - l;
    if (r > ar) { r = ar; l = span - r; if (l > al) l = al; }
    if (l > 255) l = 255;
    if (r > 255) r = 255;
    *pl = l; *pr = r;
}
/* Tile-ring loader. 02:8172 (A = 0 for the left edge, $100 for the right edge, added to the camera):
 * load that many extra columns beyond the screen so the margins hold real map data. 02:82B3 (full fill
 * on map load): start the 512 px ring at the left margin edge instead of the 256 px page boundary. */
static void SbRingHook(CpuState *cpu, uint32_t pc)
{
    if (g_wsEdge <= 0) return;
    int x = cpu->X & 0xFFFF, cam = (int16_t)PW(0x33a + x), mapw = PW(0x342 + x), l, r;
    SbMargins(cam, mapw, g_wsEdge, &l, &r);
    switch (pc & 0x7FFFFF) {
    case 0x028172: cpu->A = (cpu->A & 0xFFFF) == 0x100 ? (uint16_t)(0x100 + r) : (uint16_t)(-l); break;
    case 0x0282B3: cpu->A = (uint16_t)((cam - l) & 0x0FF0); break;
    case 0x0281C7:   /* row loader (vertical scroll): its 512 px row starts at the 256 px page of the camera; start at the page of the LEFT MARGIN edge so the whole widened window is covered (runs stay page aligned) */
        cpu->A = (uint16_t)(cam - l); break;

    }
}
/* Object draw loop (00:85C4): an object is skipped unless it overlaps the 256 px screen. Widen the
 * horizontal test to the live widescreen window. Fields: +0 x, +8 left extent, +C right extent. */
static void SbCullHook(CpuState *cpu, uint32_t pc)
{
    if ((pc & 0x7FFFFF) != 0x0085D3) return;
    int ox = cpu->X & 0xFFFF;
    int x = (int16_t)PW(ox), cam = (int16_t)PW(0x33a);
    int xl = x - (int16_t)PW(ox + 8) - cam, xr = x + (int16_t)PW(ox + 0xC) - cam;
    int l = g_wsL > 0 ? g_wsL : 0, r = g_wsR > 0 ? g_wsR : 0;
    interp_bridge_pre_opcode_redirect((xl < 256 + r && xr >= -l) ? 0x0085F8 : 0x00866B);
}
/* Margin refill. The game streams only the screen edge into its 512 px tile ring, so after a map entry, a
 * screen transition or a loaded state a block of the widescreen margin can still hold other tiles. When
 * the host flags that, the map-init routine (02:820E: camera from the hero + a full ring fill, which the
 * ring hook above widens to the margins) is run once from the per-frame scroll routine, with every
 * register and the direct-page scratch saved around it. */
/* BG scroll registers are 10 bits, so a camera at 0x400 or more reads back wrapped */
static int SbScrollNear(int reg, int cam)
{
    int d = (reg - cam) & 0x3FF;
    return d <= 16 || d >= 0x400 - 16;
}

/* ---- native ring regeneration (test) ---- */
static int SbBlockWords(int X, int px, int py, uint16_t w[4])
{
    int mapw = PW(0x342 + X), maph = PW(0x344 + X);
    if (px < 0 || py < 0 || px >= mapw || py >= maph) return 0;
    int ppr = mapw >> 8, base = g_ram[0x353 + X];
    int page = (ppr * (py >> 8) + (px >> 8) + base) & 0xFF;
    int Y = (page << 8) | (((py >> 4) & 15) << 4) | ((px >> 4) & 15);
    int id = g_ram[Y], ent = (PW(0x35A + X) + id * 8) & 0xFFFF;
    for (int k = 0; k < 4; k++) w[k] = (uint16_t)((PW(ent + 2 * k) & PW(0x35C + X)) | g_ram[0x36B + X]);
    return 1;
}
static int SbVramIdx(int layer, int tx, int ty)
{
    int sc = g_ppu->bgXsc[layer], base = (sc & 0xFC) << 8;
    return (base + (ty & 31) * 32 + (tx & 31) + (((tx >> 5) & 1) ? 0x400 : 0) + (((ty >> 5) & 1) ? ((sc & 1) ? 0x800 : 0x400) : 0)) & 0x7FFF;
}
/* Self-healing ring: the game streams one 512 px ring of tiles around the camera, so the extra
 * widescreen columns (and rows after vertical scrolling) can hold stale tiles. Regenerate the visible
 * window from the game's own map data and block table and fix whatever differs. A layer is only
 * touched when its native 256 px window already agrees with the map data (skips the mist layer). */
static void SbHeal(int layer, int camx, int camy, int l, int r)
{
    int X = layer * 4, x0 = (camx - l) / 8, x1 = (camx + 256 + r + 7) / 8, y0 = camy / 8, y1 = (camy + 232) / 8;
    if (x0 < 0) x0 = 0;
    int ok = 0, tot = 0;
    for (int ty = y0; ty < y1; ty += 3)
        for (int tx = camx / 8; tx < camx / 8 + 32; tx += 3) {
            uint16_t w[4];
            if (!SbBlockWords(X, tx * 8, ty * 8, w)) continue;
            tot++;
            if (g_ppu->vram[SbVramIdx(layer, tx, ty)] == w[(ty & 1) * 2 + (tx & 1)]) ok++;
        }
    if (tot < 20 || ok * 10 < tot * 6) return;
    for (int ty = y0; ty < y1; ty++)
        for (int tx = x0; tx < x1; tx++) {
            uint16_t w[4];
            if (!SbBlockWords(X, tx * 8, ty * 8, w)) continue;
            g_ppu->vram[SbVramIdx(layer, tx, ty)] = w[(ty & 1) * 2 + (tx & 1)];
        }
}
static void SoulBlazerBeginFrame(unsigned n)
{
    (void)n;
    SbMenu_ApplyEdges();
    static int hooked;
    if (!hooked) { hooked = 1; interp_bridge_add_pre_opcode_hook(0x0085D3, SbCullHook);
        interp_bridge_add_pre_opcode_hook(0x028172, SbRingHook); interp_bridge_add_pre_opcode_hook(0x0282B3, SbRingHook);
        msu1_set_track_resolver(SbMsuResolve, NULL);
        interp_bridge_add_pre_opcode_hook(0x008349, SbMsuNmi);
        interp_bridge_add_pre_opcode_hook(0x02B8F4, SbMsuSelect); interp_bridge_add_pre_opcode_hook(0x00AD33, SbMsuSelect);
        interp_bridge_add_pre_opcode_hook(0x00ACB6, SbMsuFade); interp_bridge_add_pre_opcode_hook(0x00ACC3, SbMsuBossBug);
        interp_bridge_add_pre_opcode_hook(0x04F583, SbMsuPauseStart); interp_bridge_add_pre_opcode_hook(0x04F5C7, SbMsuPauseEnd); }
    if (!g_ppu) return;
    PpuSetWidescreenViewAnchor(g_ppu, true);
    {   /* Dialogue typing: the game reloads a per-character delay counter with 3 and counts it
         * down, so a character appears every 3 frames. The counter lives in a small script frame
         * whose address shifts between text lines, so find it by its 3,2,1 countdown and cap it. */
        enum { LO = 0x1f80, HI = 0x1ff0 };
        static uint8_t p1[HI - LO], p2[HI - LO];
        static int ctr = -1, idle;
        int ts = SbMenu_TextSpeed(), cap = ts >= 2 ? 1 : ts == 1 ? 2 : 3;
        if (ts) {
            for (int a = LO; a < HI; a++)
                if (p2[a - LO] == 3 && p1[a - LO] == 2 && g_ram[a] == 1) { ctr = a; idle = 0; }
            if (ctr >= 0) {
                int v = g_ram[ctr];
                if (v >= 1 && v <= 3) idle = 0; else if (++idle > 45) ctr = -1;
                if (ctr >= 0 && v > cap && v <= 3) g_ram[ctr] = (uint8_t)cap;
                if (ts == 3 && ctr >= 0 && v >= 1 && v <= 3) { if (g_textRun < 1500) g_textBusy = 1; g_textRun++; }
                else { g_textBusy = 0; g_textRun = 0; }
            } else { g_textBusy = 0; g_textRun = 0; }
        } else { ctr = -1; g_textBusy = 0; g_textRun = 0; }
        memcpy(p2, p1, sizeof p1);
        memcpy(p1, g_ram + LO, sizeof p1);
    }
    {
        int mapw = PW(0x342), camx = PW(0x33a);
        int span = 2 * g_ppu->extraLeftRight, l = 0, r = 0;
        /* Scrolling world view: sprites + BG2 on the main screen (menus use BG2+BG3 only), a map wider
         * than one screen, and the displayed BG2 scroll agrees with the game's camera. Anything else
         * (menus, fixed rooms, cutscenes, title) stays the authentic centred 4:3 picture. */
        int gp = (g_ppu->screenEnabled[0] & 0x10) && mapw > 256 && PW(0x344) > 0 && PW(0x3ca) >= 0xA0
                 && (SbScrollNear(g_ppu->hScroll[1], camx) || SbScrollNear(g_ppu->hScroll[0], camx));
        if (gp && span > 0 && !SbMenu_BlackEdges()) {
            SbMargins(camx, mapw, span, &l, &r);
        }
        if (gp && span > 0 && !SbMenu_BlackEdges() && (l || r)) { SbHeal(0, camx, PW(0x33c), l, r); SbHeal(1, PW(0x33e), PW(0x340), l, r); }
        g_wsEdge = SbMenu_BlackEdges() ? 0 : span;   /* ring loader margins, also on the first frame of a map */
        g_wsSpan = (gp && !SbMenu_BlackEdges()) ? span : 0; g_wsGp = gp;
        PpuSetExtraSideSpace(g_ppu, l, r, 0);
        g_wsL = SbMenu_WideActors() ? l : -16; g_wsR = SbMenu_WideActors() ? r : -16;
        if (gp && !SbMenu_BlackEdges()) {
            int hud = SbMenu_HudCorners();
            PpuSetWidescreenLayerClamp(g_ppu, 0x04);            /* BG3 (HUD/text) stays authentic 256 px */
            PpuSetWidescreenLayerMirror(g_ppu, 0x00);
            PpuSetWidescreenHudSplit(g_ppu, hud ? 46 : 0, 120, 130);   /* LVL/EXP/HP left, GEM counts right */
            PpuSetWidescreenHudBottomBand(g_ppu, 0, 0);
            PpuSetWidescreenHudAlwaysVisible(g_ppu, hud != 0);
            PpuSetWidescreenCenterBand(g_ppu, hud ? 46 : 0, 224, 8, 248);   /* dialogue boxes stay centred */
        } else {
            PpuSetWidescreenLayerClamp(g_ppu, 0x0F); PpuSetWidescreenLayerMirror(g_ppu, 0x00);
            PpuSetWidescreenHudSplit(g_ppu, 0, 0, 0);
            PpuSetWidescreenHudBottomBand(g_ppu, 0, 0);
            PpuSetWidescreenHudAlwaysVisible(g_ppu, false);
            PpuSetWidescreenCenterBand(g_ppu, 0, 0, 0, 0);
        }
        if (g_ppu->renderBuffer) memset(g_ppu->renderBuffer, 0, (size_t)g_ppu->renderPitch * 224);
    }
}

static void SoulBlazerPrepareFrame(int dw, int dh, int *w, int *h)
{
    *h = 224; *w = 256;
    if (SbMenu_AspectMode() == kSbAspect_4x3 || dw <= 0 || dh <= 0) return;
    double a = SbMenu_FixedAspect();
    if (a <= 0.0) a = (double)dw / (double)dh;
    int fw = ((int)(a * 224.0 + 0.5) / 2) * 2;
    if (fw < 256) fw = 256;
    /* Sprite X is 9-bit: live margins l+r must stay <= 256, so cap at 512
     * (anything wider leaves an unreachable, black/garbage sliver). */
    if (fw > 512) fw = 512;
    if (fw > kPpuMaxFrameWidth) fw = kPpuMaxFrameWidth;
    *w = fw;
}
static void SoulBlazerComputeViewport(int fw, int fh, int dw, int dh, SnesDisplayViewport *vp)
{
    double disp = SbMenu_AspectMode() == kSbAspect_4x3 ? 4.0 / 3.0 : (double)fw / fh;
    double sx = dw / (disp * fh), sy = (double)dh / fh, sc = sx < sy ? sx : sy;
    vp->height = (int)(fh * sc + 0.5);
    vp->width  = (int)(disp * fh * sc + 0.5);
    vp->x = (dw - vp->width) / 2;
    vp->y = (dh - vp->height) / 2;
}
static int SoulBlazerWindowBaseWidth(int fw) { (void)fw; return SbMenu_WindowBaseWidth(); }
static int SoulBlazerWindowBaseHeight(void) { return 224; }
static const char kDefaultIni[] =
    "[General]\n"
    "# Automatically save state on quit and reload on start\n"
    "Autosave = 0\n"
    "\n"
    "# Disable the SDL_Delay that happens each frame (slightly better\n"
    "# perf if your display is set to exactly 60hz)\n"
    "DisableFrameDelay = 0\n"
    "\n"
    "[Graphics]\n"
    "# Render real extra picture on the sides to fit the window (no stretching)\n"
    "Widescreen = 1\n"
    "\n"
    "# Window size (Auto or WidthxHeight)\n"
    "WindowSize = Auto\n"
    "\n"
    "# Fullscreen mode (0=windowed, 1=desktop fullscreen, 2=fullscreen w/mode change)\n"
    "Fullscreen = 0\n"
    "\n"
    "# Window scale (1=100%, 2=200%, 3=300%, etc.)\n"
    "WindowScale = 3\n"
    "\n"
    "# Use the optimized SNES PPU implementation\n"
    "NewRenderer = 1\n"
    "\n"
    "# Don't keep the aspect ratio\n"
    "IgnoreAspectRatio = 0\n"
    "\n"
    "# Remove the sprite limits per scan line\n"
    "NoSpriteLimits = 1\n"
    "\n"
    "[Sound]\n"
    "EnableAudio = 1\n"
    "# 0..100; VolumeUp / VolumeDown move it in 5% steps and show a bar.\n"
    "Volume = 100\n"
    "AudioFreq = 32000\n"
    "AudioChannels = 2\n"
    "AudioSamples = 512\n"
    "\n"
    "[KeyMap]\n"
    "# This section is for system-level shortcuts (save/load state,\n"
    "# fullscreen, pause, etc.). The 12 SNES controller buttons live\n"
    "# in keybinds.ini next to the executable.\n"
    "Fullscreen = Alt+Return\n"
    "Reset = Ctrl+r\n"
    "Pause = Shift+p\n"
    "PauseDimmed = p\n"
    "Turbo = Tab\n"
    "WindowBigger = Ctrl+Up\n"
    "WindowSmaller = Ctrl+Down\n"
    "VolumeUp = Keypad +\n"
    "VolumeDown = Keypad -\n"
    "DisplayPerf = f\n"
    "ToggleRenderer = r\n"
    "SaveStateMenu = F11\n"
    "Rewind = F12\n"
    "Load =      F1,     F2,     F3,     F4,     F5,     F6,     F7,     F8,     F9,     F10\n"
    "Save = Shift+F1,Shift+F2,Shift+F3,Shift+F4,Shift+F5,Shift+F6,Shift+F7,Shift+F8,Shift+F9,Shift+F10\n"
    "\n"
    "[GamepadMap]\n"
    "# Enable each player's gamepad slot. SDL_GameController-compatible\n"
    "# controllers (Xbox, PlayStation, Switch Pro, etc.) auto-detect\n"
    "# when plugged in. Set to false to force keyboard-only.\n"
    "EnableGamepad1 = true\n"
    "EnableGamepad2 = true\n"
    "\n"
    "# Default Xbox-layout mapping. Order matches kKeys_Controls:\n"
    "#   Up, Down, Left, Right, Select, Start, A, B, X, Y, L, R\n"
    "# Edit + restart to rebind. Shoulder = L1/Lb (top), trigger = L2.\n"
    "Controls =   DpadUp, DpadDown, DpadLeft, DpadRight, Back, Start, B, A, Y, X, Lb, Rb\n"
    "ControlsP2 = DpadUp, DpadDown, DpadLeft, DpadRight, Back, Start, B, A, Y, X, Lb, Rb\n";

static void SoulBlazerConfigureLauncher(RecompLauncherCGameInfo *gi)
{
    gi->window_icon_path = "assets/img/icon.png";
}
static const SnesDesktopHostGame kGameHost = {
    .display_name        = "Soul Blazer",
    .window_title        = "Soul Blazer",
    .region              = SNESRECOMP_ROM_REGION,
    .rom_file            = SNESRECOMP_ROM_FILE,
    .expected_sha256_hex = SNESRECOMP_ROM_EXPECTED_SHA256,
    .expected_crc32_hex  = SNESRECOMP_ROM_EXPECTED_CRC32,
    .game_id             = SNESRECOMP_ROM_GAME_ID,
    .build_version       = SNES_GAME_VERSION,
    .game_info           = &kGameInfo,
    .num_players         = 1,
    .extra_inputs        = SoulBlazerExtraInputs,
    .want_turbo          = SoulBlazerWantTurbo,
    .begin_sim_frame     = SoulBlazerBeginFrame,
    .widescreen_supported = 1, .native_widescreen = 1,
    .prepare_frame = SoulBlazerPrepareFrame,
    .shader_supported = 1,
    .window_base_width = SoulBlazerWindowBaseWidth,
    .window_base_height = SoulBlazerWindowBaseHeight,
    .compute_viewport = SoulBlazerComputeViewport,
    .default_config_ini = kDefaultIni,
    .configure_launcher = SoulBlazerConfigureLauncher,
    .menu_hotkey = SDLK_INSERT,
    .menu_open = SbMenu_Open,
    .menu_is_open = SbMenu_IsOpen,
    .menu_event = SbMenu_Event,
    .menu_panel = SbMenu_Panel,
    /* Battery-backed SRAM shows the launcher's SAVES panel. Leave NULL for a
     * title without one. The path is exe-relative. */
    .sram_path           = "saves/save.srm",
};

#ifndef __ANDROID__
#undef main   /* desktop: keep plain main() even if SDL_main.h remapped it */
#endif
int main(int argc, char **argv)
{
    msu1_set_default_auto(true);   /* MSU-1 music: inert unless sb_msu1-<N>.pcm files are present */
    return snesrecomp_desktop_main(&kGameHost, argc, argv);
}
