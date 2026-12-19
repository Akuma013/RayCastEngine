#include <math.h>

#include "game.h"
#include "player.h"
#include "../level/map.h"

#include "../audio/audio.h"
#include "../editor/editor.h"
#include "../renderer/renderer.h"
#include "../renderer/sprites.h"
#include "../level/level.h"
#include "../weapon/weapon.h"
#include "../menu/menu.h"
#include "../input/input.h"





// int mapX = 35;  // map width
// int mapY = 13;  // map height

//MAP
// int mapW[35*13]; //walls 
// int mapF[35*13]; //floors
// int mapC[35*13]; //ceiling

sprite sp[MAX_SPRITES];
ButtonKeys Keys;


int currentMap = 0; // 0 = walls, 1 = floor, 2 = ceiling
int currrentTexture = 0; // texture id number , 0=empty
int numSprite = 0; // total number of sprites
int enemyCount = 0; //number of enemies
int buttonState = 0; // which UI button is pressed
int dragItem = 0; // indicates whether we are dragging an item or not
int currentLevel = 1; // level that we can save in file

float frame_timer = 100.0f;

float frame1, frame2, frame_time_ms;
int gameState = STATE_MENU;
int timer;
float fade;

float enemySoundTimer = 0;

void update_timer(float delta_time){
    frame_timer -= delta_time;
    // printf("%f\n", frame_timer);
}

void game_shutdown(void){
    destroy_map(&map);

    //close the audio before the program exits. Without this OpenAL is torn
    //down while its mixer thread is still running, and it prints an
    //assertion (std::__condvar ... '__e != 16') on the way out
    alcMakeContextCurrent(NULL);
    if(audioContext){alcDestroyContext(audioContext); audioContext = NULL;}
    if(audioDevice){alcCloseDevice(audioDevice); audioDevice = NULL;}
}


void restore(){
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        player[i].hp = PLAYER_MAX_HP;
        player[i].sp = STAMINA_MAX;
        player[i].tired = 0;
        player[i].hurt_flash = 0.0f;
        player[i].px=96; 
        player[i].py=(map.height - 1) * mapS - mapS/2; 
        player[i].pa=90;
        player[i].pdx=cos(degToRad(player[i].pa)); 
        player[i].pdy=-sin(degToRad(player[i].pa)); 
    }
    //co-op: stand side by side in the start cell instead of inside each other
    if(numPlayers == 2){
        player[0].px -= PLAYER_SPAWN_GAP;
        player[1].px += PLAYER_SPAWN_GAP;
    }
    map.walls[map.height * map.width - 2 * map.width + 1] = 0;
    map.walls[2 * map.width - 2] = 0;
    map.floors[2 * map.width - 2] = 8;
}

//is the player standing on the exit tile
static int on_exit_tile(const Player *p){
    return map.floors[((int)p->px >> 6 ) + ((int) p->py >> 6) * map.width] == EXIT_FLOOR;
}

//is there an exit tile within EXIT_RADIUS of the player
static int near_exit_tile(const Player *p){
    int cx = (int)p->px >> 6, cy = (int)p->py >> 6;
    int reach = (int)(EXIT_RADIUS / mapS) + 1;

    for (int y = cy - reach; y <= cy + reach; y++)
    {
        for (int x = cx - reach; x <= cx + reach; x++)
        {
            if(x < 0 || x >= map.width || y < 0 || y >= map.height){continue;}
            if(map.floors[y * map.width + x] != EXIT_FLOOR){continue;}

            float dx = (x + 0.5f) * mapS - p->px, dy = (y + 0.5f) * mapS - p->py;
            if(dx*dx + dy*dy <= EXIT_RADIUS * EXIT_RADIUS){return 1;}
        }
    }
    return 0;
}

/* One player on the exit tile, everybody else near it. With one player
 * this is just "the player is on the exit tile", same as before. */
static int level_passed(){
    int someone_on_exit = 0;
    for (int i = 0; i < numPlayers; i++)
    {
        if(!near_exit_tile(&player[i])){return 0;}
        if(on_exit_tile(&player[i])){someone_on_exit = 1;}
    }
    return someone_on_exit;
}

void game_update(){
    //2d edit
    if(gameState == STATE_EDITOR){ glutSetCursor(GLUT_CURSOR_INHERIT);mapEditor();}
    //menu
    else if(gameState == STATE_MENU){ glutSetCursor(GLUT_CURSOR_INHERIT);menu();}
    //3d game
    else{
        if (gameState == STATE_LOAD) { 
            bullet_count = 0;
            for (int i = 0; i < MAX_PLAYERS; i++){player[i].shots = 0; player[i].reload_timer = 0.0f;} //full guns
            //generate random maze
            load_data();
            generate_maze();
            load_maze();
            restore();          //players on their start first: enemies spawn away from where they really are
            spawn_enemies();
            
            load_audio();
            
            fade = 0; timer = 0; gameState = STATE_TITLE;
        }
        else if (gameState == STATE_TITLE) { //init game
            screen(1);
            timer +=1 * frame_time_ms; 
            if (timer > 3000){
                fade = 0;timer = 0; gameState = STATE_PLAY;
                //the mouse is wherever PLAY was clicked: centre it, or the first look jumps
                glutWarpPointer(centerX, centerY);
            }    
        }
        

        else if (gameState == STATE_PLAY)
        {
            //buttons
            glutSetCursor(GLUT_CURSOR_NONE);
            for (int i = 0; i < numPlayers; i++){player_move(&player[i]);}
            sprite_update();
            for (int i = 0; i < numPlayers; i++){weapon_update(&player[i], frame_time_ms);}
            // bullet_update(); ///!!!!!!!!!!!!!!!!
            render();


            if (level_passed()){
                alSourcePlay(winSource);
                fade = 0; timer = 0; gameState = STATE_WON;
            }
            
            
        }
        else if (gameState == STATE_WON) { //won screen
            
            screen(2);
            
            timer +=1 * frame_time_ms; 
            if (timer > 2000){
                fade = 0;timer = 0; gameState = STATE_LOAD;
                if(currentLevel == 3){
                    gameState = STATE_EDITOR;
                    currentLevel = 1;
                }else{
                    currentLevel++;
                    gameState = STATE_LOAD;
                }
                
            }    
        }
        else if (gameState == STATE_LOST) { //lose screen
            //reset player position
            restore();
            // px=96; 
            // py=(map.height - 1) * 64 - 32; 
            screen(3);
            timer +=1 * frame_time_ms; 
            if (timer > 5000){
                fade = 0;timer = 0; gameState = STATE_LOAD;
                currentLevel = 1;
            }    
        }
    } 
}