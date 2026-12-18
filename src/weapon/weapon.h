#ifndef WEAPON_H
#define WEAPON_H

#define MAX_BULLETS 30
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
#define WEAPON_SCALE    8       /* integer zoom of the 64x64 cell       */
#define WEAPON_FRAME_MS 45.0f   /* time each shooting frame is shown    */
#define WEAPON_KICK     6       /* pixels the gun drops while firing    */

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
extern Bullet bullet[MAX_BULLETS];

int create_bullet();
void bullet_update(int blt_indx);
void draw_bullet();
int check_bullet_collision(int blt_indx, int enm_indx);

extern int weapon_frame;    /* frame currently on screen, 0 = idle */
extern int weapon_firing;   /* 1 while the shoot animation runs    */

void weapon_fire(void);                 /* start the shoot animation */
void weapon_update(float delta_time);   /* advance it, delta in ms   */
void draw_weapon(void);                 /* blit it over frameBuffer  */

#endif