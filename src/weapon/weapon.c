#include <math.h>
#include <stdlib.h>

#include "weapon.h"
#include "../game/game.h"
#include "../game/player.h"
#include "../level/map.h"
#include "../audio/audio.h"
#include "../renderer/renderer.h"
#include "../renderer/raycaster.h"
#include "../renderer/textures.h"
#include "../input/input.h"

int bullet_count = 0;

Bullet bullet[MAX_BULLETS];

int weapon_frame  = 0;
int weapon_firing = 0;
static float weapon_frame_timer = 0.0f;


/* Called once per shot. Restarts the animation at frame 1, so holding
 * down the trigger keeps re-triggering it instead of stalling. */
void weapon_fire(void){
    weapon_firing      = 1;
    weapon_frame       = 1;
    weapon_frame_timer = WEAPON_FRAME_MS;
}


/* Walks frames 1 -> 6 and then drops back to the idle frame 0.
 * delta_time is in milliseconds (frame_time_ms). */
void weapon_update(float delta_time){
    if(!weapon_firing){
        weapon_frame = 0;
        return;
    }

    weapon_frame_timer -= delta_time;

    /* while(), not if(): a long frame can skip past several steps */
    while(weapon_frame_timer <= 0.0f){
        weapon_frame++;
        if(weapon_frame >= WEAPON_FRAMES){
            weapon_frame       = 0;
            weapon_firing      = 0;
            weapon_frame_timer = 0.0f;
            return;
        }
        weapon_frame_timer += WEAPON_FRAME_MS;
    }
}


/* Draws the current frame straight into frameBuffer, bottom-centred,
 * nearest-neighbour scaled by WEAPON_SCALE. Row 0 of frameBuffer is the
 * top of the screen, so the sheet is copied top-down with no flip.
 * Must run last in render(), after the walls and the sprites. */
void draw_weapon(void){
    const int dst_w = WEAPON_TEX_W * WEAPON_SCALE;
    const int dst_h = WEAPON_TEX_H * WEAPON_SCALE;

    /* camZ is the head bob: it swings -2.5 .. 2.5 only while walking,
     * so the gun sways sideways and dips at the ends of the swing. */
    int x_off = (int)(camZ * 2.5f);
    int y_off = (int)((2.5f - fabsf(camZ)) * 1.5f);

    /* let it lag a little behind the look direction */
    y_off += (int)(pitch_offs * 0.05f);

    /* recoil */
    if(weapon_firing){ y_off += WEAPON_KICK; }

    /* never let it lift off the bottom edge, or you see floor under it */
    if(y_off < 0){ y_off = 0; }

    const int x0 = ((RENDER_WIDTH - dst_w) >> 1) + x_off;
    const int y0 = RENDER_HEIGHT - dst_h + y_off;

    /* clip to the framebuffer up front, so the inner loops stay branch-light */
    int dx_start = (x0 < 0) ? -x0 : 0;
    int dy_start = (y0 < 0) ? -y0 : 0;
    int dx_end   = (x0 + dst_w > RENDER_WIDTH)  ? RENDER_WIDTH  - x0 : dst_w;
    int dy_end   = (y0 + dst_h > RENDER_HEIGHT) ? RENDER_HEIGHT - y0 : dst_h;

    if(dx_start >= dx_end || dy_start >= dy_end){ return; }

    /* frames are stacked vertically: frame f starts f*64*64*3 bytes in */
    const unsigned char *frame = &weapon[weapon_frame * WEAPON_TEX_W * WEAPON_TEX_H * 3];

    for(int dy = dy_start; dy < dy_end; dy++){
        const unsigned char *trow = frame + (dy / WEAPON_SCALE) * WEAPON_TEX_W * 3;
        unsigned char *dst = &frameBuffer[(((y0 + dy) * RENDER_WIDTH) + x0 + dx_start) * 3];

        for(int dx = dx_start; dx < dx_end; dx++, dst += 3){
            const unsigned char *src = trow + (dx / WEAPON_SCALE) * 3;
            if(src[0] == 255 && src[1] == 0 && src[2] == 255){ continue; }
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
        }
    }
}


void draw_bullet(){
    
    int center_x = RENDER_WIDTH >> 1;
    int center_y = horizon;

    int x, y;
    for (int bullet_id = 0; bullet_id < bullet_count; bullet_id++)
    {
        if(!bullet[bullet_id].is_active) {continue;}
        float relative_x = bullet[bullet_id].bx - player.px;
        float relative_y = bullet[bullet_id].by - player.py;

        float depth = relative_x * CS - relative_y * SN; if(depth <= 0.01f) {continue;}
        float screen_offset = relative_x * SN + relative_y * CS;

        float focal_length = RENDER_WIDTH * 0.9f;
        float height_z =  0.5f;

        float screen_X = center_x + screen_offset * focal_length / depth;
        float screen_Y = center_y + height_z * focal_length / depth;

        int scale = BULLET_SIZE * focal_length / depth;
        // int scale = (int)(BULLET_SIZE * focal_length * BULLET_RENDER_FACTOR / depth);
        if(scale < 1){scale = 1;} if(scale > RENDER_WIDTH) {scale = RENDER_WIDTH;}

        int x_start = screen_X - (scale >> 1);
        int x_end = screen_X + (scale >> 1);
        // float tx_step = (BULLET_SIZE /(float)depth);
        // float ty_step = (BULLET_SIZE / (float)depth);

        int y_start = screen_Y + (scale >> 1);
        int y_end = screen_Y - (scale >> 1);
        
        if (x_start < 0) x_start = 0;
        if (x_end > RENDER_WIDTH) x_end = RENDER_WIDTH;

        if (y_start >= RENDER_HEIGHT) y_start = RENDER_HEIGHT - 1;
        if (y_end < 0) y_end = 0;

        if (x_start >= x_end || y_start < y_end) continue;

        unsigned char *row = &frameBuffer[((int)y_start) * RENDER_WIDTH * 3];
        
        for (y = y_start; y > y_end; y--, row -= RENDER_WIDTH * 3)
        {
            unsigned char *dst = row + x_start * 3;
            for (x = x_start; x < x_end; x++, dst+= 3)
            {
                dst[0] = 255;
                dst[1] = 255;
                dst[2] = 0;
            }
            
        }
    }
    

}


int create_bullet(){
    if(bullet_count < MAX_BULLETS){

        bullet[bullet_count].is_active = 1;

        bullet[bullet_count].bx = player.px + cos(degToRad(player.pa)) * 15;
        bullet[bullet_count].by = player.py - sin(degToRad(player.pa)) * 15;
        bullet[bullet_count].ba = FixAng(player.pa);
        bullet[bullet_count].speed = 3;
            
        bullet[bullet_count].bdx = cos(degToRad(bullet[bullet_count].ba));
        bullet[bullet_count].bdy = -sin(degToRad(bullet[bullet_count].ba));
    
        bullet_count++;

        return 1;
    }
    printf("OUT OF BULLETS!!!\n");
    return 0;
}

void bullet_update(int blt_indx){
    //!(bullet[blt_indx].bx < 0 || bullet[blt_indx].bx > mapS * map.width || bullet[blt_indx].by > mapS * map.height || bullet[blt_indx].by < 0)
    int mx = bullet[blt_indx].bx / 64;
    int my = bullet[blt_indx].by / 64;
    if(!(map.walls[my*map.width + mx] > 0))
    {
        bullet[blt_indx].bx += bullet[blt_indx].bdx * dt;
        bullet[blt_indx].by += bullet[blt_indx].bdy * dt;
    } else{
        bullet[blt_indx].is_active = 0;
    }
}

/* Returns 1 only when this hit killed the enemy, 0 otherwise (missed, or
 * hurt but still standing). The old version returned 1 for any hit, but
 * nothing reads the result, so no caller changes. */
int check_bullet_collision(int blt_indx, int enm_indx){
    float dx = bullet[blt_indx].bx - sp[enm_indx].x;
    float dy = bullet[blt_indx].by - sp[enm_indx].y;

    if(dx * dx + dy * dy > ENEMY_HIT_RADIUS * ENEMY_HIT_RADIUS){ return 0; }

    bullet[blt_indx].is_active = 0;
    sp[enm_indx].hp -= BULLET_DAMAGE;

    /* same sound on every hit now, not just the killing one */
    enemyDeadSound(enm_indx);

    if(sp[enm_indx].hp <= 0){
        sp[enm_indx].hp = 0;
        sp[enm_indx].state = 0;
        return 1;
    }

    printf("enemy %d hp: %d\n", enm_indx, sp[enm_indx].hp);
    return 0;
}