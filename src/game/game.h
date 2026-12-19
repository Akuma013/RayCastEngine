#ifndef GAME_H
#define GAME_H

#define M_PI 3.14159265358979323846

// extern int mapX;  // map width
// extern int mapY;  // map height

#define MAX_SPRITES 64

//MAP
// extern int mapW[35*13]; //walls 
// extern int mapF[35*13]; //floors
// extern int mapC[35*13]; //ceiling


extern int currentMap; // 0 = walls, 1 = floor, 2 = ceiling
extern int currrentTexture; // texture id number , 0=empty
extern int numSprite; // total number of sprites
extern int enemyCount; //number of enemies
extern int buttonState; // which UI button is pressed
extern int dragItem; // indicates whether we are dragging an item or not
extern int currentLevel; // level that we can save in file

extern float enemySoundTimer;

extern float frame_timer;

extern float frame1, frame2, frame_time_ms;
extern int gameState;

//values of gameState
enum {
    STATE_EDITOR = -1, //2d level editor
    STATE_LOAD   = 0,  //build the level, then show the title
    STATE_TITLE  = 1,
    STATE_PLAY   = 2,
    STATE_WON    = 3,
    STATE_LOST   = 4,
    STATE_MENU   = 5   //player / skin selection, the game starts here
};

/* ---- level exit ---------------------------------------------------------
 * The exit is the floor tile with texture EXIT_FLOOR. A level is passed
 * when one player stands on it and every other player is within
 * EXIT_RADIUS of its centre, so in co-op nobody gets left behind.
 */
#define EXIT_FLOOR        8
#define EXIT_RADIUS       96.0f     /* 1.5 tiles                         */
extern int timer;
extern float fade;

/* ---- enemy combat -----------------------------------------------------
 * ENEMY_REACH must stay larger than ENEMY_BODY (45, in player.h): the
 * enemy stops walking at ENEMY_BODY, so if its reach were shorter it
 * could never actually land a hit.
 */
#define ENEMY_MAX_HP      100
#define BULLET_DAMAGE     25        /* 4 shots to drop one skeleton      */
#define ENEMY_DAMAGE      8         /* per hit, per enemy                */
#define ENEMY_ATTACK_CD   700.0f    /* ms between hits from one enemy    */
#define ENEMY_REACH       52.0f     /* how close it must be to swing     */
#define ENEMY_HIT_RADIUS  26.0f     /* bullet vs enemy overlap           */

/* red screen flash when the player is hit */
#define HURT_FLASH_MS     320.0f    /* how long one flash lasts          */
#define HURT_FLASH_MAX    80        /* peak strength, 0..255             */

typedef struct
{
    int type; //static, key, enemy
    int state; //on/off
    int map; //texture to show
    float x, y, z; //position 
    int r, g, b; //color
    int hp;           //health, only meaningful for enemies (type 3)
    float atk_timer;  //ms left before this enemy may hit the player again
}sprite;

typedef struct
{
    int w, a, d, s;
    int shift;

}ButtonKeys;

void update_timer(float delta_time);
void game_update();
void restore();
void game_shutdown(void);

extern sprite sp[MAX_SPRITES];
extern ButtonKeys Keys;



#endif