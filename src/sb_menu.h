/* Soul Blazer -- F1 settings menu (pixel-art, game-owned).
 * Hooks into SnesDesktopHostGame.menu_*; see src/gun_menu.c. */
#pragma once
#include <stdint.h>
#include "desktop/sdl_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

void SbMenu_Open(void);
int  SbMenu_IsOpen(void);
void SbMenu_Event(const SDL_Event *ev, int pad_button);
const uint32_t *SbMenu_Panel(int *w, int *h);

/* Aspect ratio setting, shared with the presenter in main.c. */
enum { kSbAspect_Auto, kSbAspect_4x3, kSbAspect_16x9, kSbAspect_16x10,
       kSbAspect_21x9, kSbAspect_Count };
int    SbMenu_BlackEdges(void);      /* SIDE EDGES = BLACK: original 4:3 picture only */
void   SbMenu_ApplyEdges(void);      /* per-frame widescreen margin policy */
int    SbMenu_AspectMode(void);      /* effective mode (4x3 when widescreen is off) */
double SbMenu_FixedAspect(void);     /* displayed w/h of a fixed mode; 0 for Auto */
int    SbMenu_WindowBaseWidth(void);
int    SbMenu_WideActors(void);      /* draw actors in the margins */
int    SbMenu_HudCorners(void);      /* pin the BG3 HUD to the frame corner */
int    SbMenu_SwapAB(void);          /* 1: A confirms / B cancels in menus and dialogue */
int    SbMenu_TextSpeed(void);       /* 0 normal, 1 fast, 2 fastest dialogue typing */
int    SbMenu_ViewSlide(void);       /* slide the view at room edges */ /* window width at scale 1 (height is 224) */

#ifdef __cplusplus
}
#endif
