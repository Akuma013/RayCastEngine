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

Bullet bullet[MAX_BULLETS * MAX_PLAYERS];


/* Called once per shot. Restarts the animation at frame 1, so holding
 * down the trigger keeps re-triggering it instead of stalling. */
void weapon_fire(Player *p){
    p->weapon_firing      = 1;
    p->weapon_frame       = 1;
    p->weapon_frame_timer = WEAPON_FRAME_MS;
}


/* Starts a reload. Nothing happens if one is already running (pressing
 * the button again does not start it over) or if the gun is still full. */
void weapon_reload(Player *p){
    if(p->reload_timer > 0.0f || p->shots == 0){ return; }
    p->reload_timer = WEAPON_RELOAD_MS;
}


/* Counts a running reload down, then walks the shoot animation through
 * frames 1 -> 6 and drops back to the idle frame 0.
 * delta_time is in milliseconds (frame_time_ms). */
void weapon_update(Player *p, float delta_time){
    if(p->reload_timer > 0.0f){
        p->reload_timer -= delta_time;
        if(p->reload_timer <= 0.0f){
            p->reload_timer = 0.0f;
            p->shots = 0;       //full again
        }
    }

    if(!p->weapon_firing){
        p->weapon_frame = 0;
        return;
    }

    p->weapon_frame_timer -= delta_time;

    /* while(), not if(): a long frame can skip past several steps */
    while(p->weapon_frame_timer <= 0.0f){
        p->weapon_frame++;
        if(p->weapon_frame >= WEAPON_FRAMES){
            p->weapon_frame       = 0;
            p->weapon_firing      = 0;
            p->weapon_frame_timer = 0.0f;
            return;
        }
        p->weapon_frame_timer += WEAPON_FRAME_MS;
    }
}


/* Draws the current frame straight into the player's view, bottom-centred,
 * nearest-neighbour scaled. Row 0 of the view is its top, so the sheet is
 * copied top-down with no flip.
 * Must run last in render_view(), after the walls and the sprites. */
void draw_weapon(const Player *p){
    /* WEAPON_SCALE is for a full screen view. Everything in a split-screen
     * view is drawn smaller, so the gun is too. */
    int zoom = (int)(WEAPON_SCALE * VIEW_ZOOM);
    if(zoom < 1){ zoom = 1; }

    const int dst_w = WEAPON_TEX_W * zoom;
    const int dst_h = WEAPON_TEX_H * zoom;

    /* camZ is the head bob: it swings -2.5 .. 2.5 only while walking,
     * so the gun sways sideways and dips at the ends of the swing. */
    int x_off = (int)(p->camZ * 2.5f);
    int y_off = (int)((2.5f - fabsf(p->camZ)) * 1.5f);

    /* let it lag a little behind the look direction */
    y_off += (int)(p->pitch * 0.05f);

    /* recoil */
    if(p->weapon_firing){ y_off += WEAPON_KICK; }

    /* reloading: the gun goes down out of view and comes back up, one
     * smooth dip over the whole reload */
    if(p->reload_timer > 0.0f){
        float done = 1.0f - p->reload_timer / WEAPON_RELOAD_MS;    // 0 .. 1
        y_off += (int)(sinf(done * M_PI) * WEAPON_RELOAD_DROP * zoom);
    }

    /* never let it lift off the bottom edge, or you see floor under it */
    if(y_off < 0){ y_off = 0; }

    const int x0 = ((viewW - dst_w) >> 1) + x_off;
    const int y0 = RENDER_HEIGHT - dst_h + y_off;

    /* clip to the view up front, so the inner loops stay branch-light */
    int dx_start = (x0 < 0) ? -x0 : 0;
    int dy_start = (y0 < 0) ? -y0 : 0;
    int dx_end   = (x0 + dst_w > viewW)  ? viewW  - x0 : dst_w;
    int dy_end   = (y0 + dst_h > RENDER_HEIGHT) ? RENDER_HEIGHT - y0 : dst_h;

    if(dx_start >= dx_end || dy_start >= dy_end){ return; }

    /* frames are stacked vertically: frame f starts f*64*64*3 bytes in */
    const unsigned char *frame = &weapon[p->weapon_frame * WEAPON_TEX_W * WEAPON_TEX_H * 3];

    for(int dy = dy_start; dy < dy_end; dy++){
        const unsigned char *trow = frame + (dy / zoom) * WEAPON_TEX_W * 3;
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


void draw_bullet(const Player *p){
    
    int center_x = viewW >> 1;
    int center_y = horizon;

    int x, y;
    for (int bullet_id = 0; bullet_id < bullet_count; bullet_id++)
    {
        if(!bullet[bullet_id].is_active) {continue;}
        float relative_x = bullet[bullet_id].bx - p->px;
        float relative_y = bullet[bullet_id].by - p->py;

        float depth = relative_x * CS - relative_y * SN; if(depth <= 0.01f) {continue;}
        float screen_offset = relative_x * SN + relative_y * CS;

        float focal_length = VIEW_FOCAL;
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
        if (x_end > viewW) x_end = viewW;

        if (y_start >= RENDER_HEIGHT) y_start = RENDER_HEIGHT - 1;
        if (y_end < 0) y_end = 0;

        if (x_start >= x_end || y_start < y_end) continue;

        unsigned char *row = &viewBuffer[((int)y_start) * RENDER_WIDTH * 3];
        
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


/* Fires one bullet for player p, returns 1 if it did.
 * A gun holds MAX_BULLETS and is refilled with weapon_reload(); it does
 * not fire while that is going on. All bullets share one array. A bullet
 * that has hit something leaves its slot free for the next one, so the
 * array does not fill up however often the guns are reloaded. */
int create_bullet(Player *p){
    if(p->reload_timer > 0.0f){ return 0; }     //still reloading

    if(p->shots >= MAX_BULLETS){
        printf("OUT OF BULLETS!!!\n");
        return 0;
    }

    //a slot: one that a spent bullet left behind, or a new one at the end
    int b = bullet_count;
    for (int i = 0; i < bullet_count; i++)
    {
        if(!bullet[i].is_active){b = i; break;}
    }
    if(b >= MAX_BULLETS * MAX_PLAYERS){ return 0; }     //every slot is a bullet still in the air

    p->shots++;

    bullet[b].is_active = 1;

    bullet[b].bx = p->px + cos(degToRad(p->pa)) * 15;
    bullet[b].by = p->py - sin(degToRad(p->pa)) * 15;
    bullet[b].ba = FixAng(p->pa);
    bullet[b].speed = 3;
        
    bullet[b].bdx = cos(degToRad(bullet[b].ba));
    bullet[b].bdy = -sin(degToRad(bullet[b].ba));

    if(b == bullet_count){bullet_count++;}

    return 1;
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