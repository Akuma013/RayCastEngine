#ifndef PLAYER_H
#define PLAYER_H

extern float dt;

#define ENEMY_BODY 45
#define PLAYER_MAX_HP 100

/* ---- stamina --------------------------------------------------------------
 * Running uses stamina up, everything else fills it again. A player who
 * runs it down to nothing is out of breath: no more running until it is
 * back up to STAMINA_RECOVER, however long the run key is held.
 */
#define STAMINA_MAX      100.0f
#define STAMINA_DRAIN    0.025f     /* per ms of running: full to empty in 4 s      */
#define STAMINA_REGEN    0.020f     /* per ms of not running: empty to full in 5 s  */
#define STAMINA_RECOVER  25.0f      /* out of breath until it is back to this       */

#define MAX_PLAYERS 2

/* ---- player skins ------------------------------------------------------
 * assets/textures/players.ppm is one 64 x (64*8) sheet: 8 skins of 64x64
 * stacked top to bottom, 255,0,255 (magenta) is the transparent key.
 * The skin is picked in the menu and it is what the other player sees
 * walking around in the world.
 */
#define PLAYER_SKINS   8
#define PLAYER_TEX_W   64
#define PLAYER_TEX_H   64
#define PLAYER_SIZE    48      /* world height of a player seen by the other */
#define PLAYER_Z       20      /* same z as the enemies: feet on the floor   */

/* co-op start: both players share the start cell, this far left and right
 * of its centre. Keep it under 17 so they stay clear of the side walls. */
#define PLAYER_SPAWN_GAP 16


extern float CS, SN;

typedef struct {
    float px, py, pdx, pdy, pa, sdx, sdy;
    float speed;
    int hp;
    float sp;           //stamina, 0..STAMINA_MAX
    int tired;          //1 = out of breath, cannot run until sp is back to STAMINA_RECOVER

    /* these were globals while there was only one player. Every player has
     * their own view now, so every player needs their own copy. */
    float pitch;        //look up / down, in pixels
    float camZ;         //head bob
    int bob_up;         //1 while the bob is on its way up
    float hurt_flash;   //ms left on the red damage flash, 0 = none
    int skin;           //which cell of players[] the other player sees

    int weapon_frame;           /* frame currently on screen, 0 = idle */
    int weapon_firing;          /* 1 while the shoot animation runs    */
    float weapon_frame_timer;
    int shots;                  /* bullets fired since the last reload */
    float reload_timer;         /* ms left of the reload, 0 = not reloading */
}Player;

extern Player player[MAX_PLAYERS];
extern int numPlayers;   // 1 = single player, 2 = split-screen co-op


float degToRad(float a);
float FixAng(float a);
void player_move(Player *p);
void player_rotate(Player *p, float amount);
void player_interact(Player *p);
int player_walking(const Player *p);
int blockedByEnemy(const Player *p, float x, float y);
Player *nearest_player(float x, float y);


void player_bob(float delta_time);

#endif
