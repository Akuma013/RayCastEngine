#include "hud.h"
#include "renderer.h"
#include "textures.h"

#include "../game/player.h"

/* Draws one 128x16 sheet into the view at x0, y0, zoom times bigger, but
 * only its columns left of `cut` (HUD_TEX_W = all of it). Row 0 of the
 * view is its top, so the sheet is copied top-down with no flip. */
static void draw_hud_sheet(const unsigned char *sheet, int x0, int y0, int zoom, int cut){
    int dst_w = cut * zoom;
    int dst_h = HUD_TEX_H * zoom;

    /* clip to the view up front, so the inner loops stay branch-light */
    int dx_start = (x0 < 0) ? -x0 : 0;
    int dy_start = (y0 < 0) ? -y0 : 0;
    int dx_end   = (x0 + dst_w > viewW)  ? viewW  - x0 : dst_w;
    int dy_end   = (y0 + dst_h > RENDER_HEIGHT) ? RENDER_HEIGHT - y0 : dst_h;

    if(dx_start >= dx_end || dy_start >= dy_end){ return; }

    for(int dy = dy_start; dy < dy_end; dy++){
        const unsigned char *trow = sheet + (dy / zoom) * HUD_TEX_W * 3;
        unsigned char *dst = &viewBuffer[(((y0 + dy) * RENDER_WIDTH) + x0 + dx_start) * 3];

        for(int dx = dx_start; dx < dx_end; dx++, dst += 3){
            const unsigned char *src = trow + (dx / zoom) * 3;
            if(src[0] == 255 && src[1] == 0 && src[2] == 255){ continue; }
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
        }
    }
}

/* Where a bar stops: the column between x0 (empty) and x1 (full) that
 * matches value out of max. Anything above zero shows at least one column,
 * so a player with 1 hp left still sees that there is something left. */
static int bar_cut(float value, float max, int x0, int x1){
    if(value <= 0){ return x0; }
    if(value >= max){ return HUD_TEX_W; }   //full: the whole sheet, right end cap included

    int cut = x0 + (int)((x1 - x0) * value / max);
    return (cut <= x0) ? x0 + 1 : cut;
}

/* Bottom left corner of the player's view: the empty frame, then the
 * stamina bar, then the health bar. Runs last in render_view(), over the
 * damage flash, so the bars keep their own colours. */
void draw_hud(const Player *p){
    int zoom = (viewW == RENDER_WIDTH) ? HUD_SCALE : HUD_SCALE_SPLIT;
    int x0 = HUD_MARGIN * zoom;
    int y0 = RENDER_HEIGHT - (HUD_TEX_H + HUD_MARGIN) * zoom;

    /* the health sheet holds two frames, the second one HUD_TEX_H rows
     * down. txt_map is the animation clock of the enemies (0..3, a step
     * about every 100 ms), halved so the bar shimmers a bit slower. */
    const unsigned char *hp_frame = &hp_bar[((txt_map >> 1) & 1) * HUD_TEX_W * HUD_TEX_H * 3];

    draw_hud_sheet(hp_sp_frame, x0, y0, zoom, HUD_TEX_W);
    draw_hud_sheet(sp_bar,      x0, y0, zoom, bar_cut(p->sp, STAMINA_MAX, SP_BAR_X0, SP_BAR_X1));
    draw_hud_sheet(hp_frame,    x0, y0, zoom, bar_cut(p->hp, PLAYER_MAX_HP, HP_BAR_X0, HP_BAR_X1));
}
