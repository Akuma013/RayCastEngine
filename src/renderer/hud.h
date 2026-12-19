#ifndef HUD_H
#define HUD_H

#include "../game/player.h"

/* ---- health and stamina bars -------------------------------------------
 * Three sheets, all 128 pixels wide and drawn on top of each other at the
 * same position, 255,0,255 (magenta) is the transparent key:
 *   hp_sp_frame   128x16   the empty frame, the background
 *   sp_bar        128x16   the stamina bar
 *   hp_bar        128x32   the health bar, two 128x16 frames on top of
 *                          each other that are swapped to animate it
 * A bar that is not full is simply drawn less far to the right. The
 * numbers below are the columns of the sheet where the part that empties
 * starts and stops; what is left of X0 is the end cap and always drawn.
 */
#define HUD_TEX_W        128
#define HUD_TEX_H        16
#define HUD_SCALE        3      /* zoom of the sheets on a full screen view */
#define HUD_SCALE_SPLIT  2      /* and on a split-screen view               */
#define HUD_MARGIN       4      /* gap to the corner of the view, in sheet pixels */

#define HP_BAR_X0        16     /* health: columns 16..85  */
#define HP_BAR_X1        86
#define SP_BAR_X0        19     /* stamina: columns 19..84 */
#define SP_BAR_X1        85

void draw_hud(const Player *p);     // blit the bars of player p over their view

#endif
