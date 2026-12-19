#ifndef WEAPON_H
#define WEAPON_H

#include "../game/player.h"

#define MAX_BULLETS 30      /* bullets in a full gun, per player */
#define BULLET_SIZE 1
#define BULLET_RENDER_FACTOR 0.1f

/* ---- held weapon (HUD sprite) ----------------------------------------
 * assets/textures/weapon.ppm is one 64 x (64*7) sheet: 7 frames of
 * 64x64 stacked top to bottom. Frame 0 is the idle pose, frames 1..6 are
 * the shooting animation. 255,0,255 (magenta) is the transparent key.
 */
#define WEAPON_TEX_W    64
#define WEAPON_TEX_H    64
#define WEAPON_FRAMES   7
#define WEAPON_SCALE    8       /* integer zoom of the 64x64 cell, on a full screen view */
#define WEAPON_FRAME_MS 45.0f   /* time each shooting frame is shown    */
#define WEAPON_KICK     6       /* pixels the gun drops while firing    */

/* ---- reloading ----------------------------------------------------------
 * R on the keyboard, X on the gamepad. The gun is lowered out of view and
 * comes back full WEAPON_RELOAD_MS later; it cannot be fired in between.
 */
#define WEAPON_RELOAD_MS   1500.0f
#define WEAPON_RELOAD_DROP 30      /* how far the gun is lowered, in pixels of its 64x64 cell */

typedef struct
{
    float bx;
    float by;
    float ba;

    float bdx;
    float bdy;

    int is_active;
    int speed;

}Bullet;

extern int bullet_count;
extern Bullet bullet[MAX_BULLETS * MAX_PLAYERS];

int create_bullet(Player *p);
void bullet_update(int blt_indx);
void draw_bullet(const Player *p);
int check_bullet_collision(int blt_indx, int enm_indx);

/* the animation state (weapon_frame, weapon_firing) lives in Player,
 * every player holds their own gun */
void weapon_fire(Player *p);                      /* start the shoot animation */
void weapon_reload(Player *p);                    /* start refilling the gun   */
void weapon_update(Player *p, float delta_time);  /* advance it, delta in ms   */
void draw_weapon(const Player *p);                /* blit it over their view   */

#endif