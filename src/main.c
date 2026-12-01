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
#include "desktop/config.h"
#include "desktop/display_aspect.h"
#include "sb_menu.h"
#include "recomp_launcher.h"
static inline int PW(int a) { return g_ram[a] | (g_ram[a + 1] << 8); }
static inline int PB(int a) { return g_ram[a]; }
static int g_wsL, g_wsR;
static void SoulBlazerBeginFrame(unsigned n)
{
    (void)n;
    SbMenu_ApplyEdges();
    if (!g_ppu) return;
    PpuSetWidescreenViewAnchor(g_ppu, true);
    PpuSetExtraSideSpace(g_ppu, 0, 0, 0);
    g_wsL = g_wsR = 0;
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
    return snesrecomp_desktop_main(&kGameHost, argc, argv);
}
