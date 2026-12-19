#include <GL/freeglut.h>
#include <math.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_gamecontroller.h>

#include "input.h"
#include "../game/game.h"
#include "../game/player.h"
#include "../level/map.h"
#include "../audio/audio.h"

#include "../renderer/renderer.h"
#include "../editor/editor.h"
#include "../level/level.h"
#include "../weapon/weapon.h"
#include "../menu/menu.h"

float delta_x;
float delta_y;
float pitch_sens = 0.1f;
float sensitivity = 0.02f;
int centerX = 1920 >> 1;
int centerY = 1080 >> 1;
 

static SDL_GameController *controller = NULL;
float padLeftX = 0.0f;
float padLeftY = 0.0f;
static float padRightX = 0.0f;
static float padRightY = 0.0f;

static int padShoot = 0;
static int padShootPrevious = 0;
static float deadzone = 0.15f;

static int padInteract = 0;
static int padInteractPrev = 0;

static int padReload = 0;
static int padReloadPrev = 0;

//menu buttons
static int padPrevSkin = 0, padPrevSkinPrevious = 0;
static int padNextSkin = 0, padNextSkinPrevious = 0;
static int padStart = 0, padStartPrevious = 0;

int padRun = 0;

int keyboardPlayer = 0;
int gamepadPlayer = 0;


void init_gamepad() {
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);

            if (controller) {
                printf("Gamepad connected: %s\n",
                       SDL_GameControllerName(controller));
                break;
            }
        }
    }
}

const char *gamepad_name(void){
    if(!controller) {return NULL;}

    const char *name = SDL_GameControllerName(controller);
    return name ? name : "gamepad";
}

//look, clamped like the mouse look
static void player_pitch(Player *p, float amount){
    p->pitch += amount;
    if(p->pitch > 300) {p->pitch = 300;}
    if(p->pitch < -300) {p->pitch = -300;}
}

void update_gamepad(){
    if(!SDL_WasInit(SDL_INIT_GAMECONTROLLER)) return;

    SDL_GameControllerUpdate();

    //unplugged
    if(controller && !SDL_GameControllerGetAttached(controller)){
        printf("Gamepad disconnected\n");
        SDL_GameControllerClose(controller);
        controller = NULL;
    }
    //plugged in after the game was started: the menu picks it up
    if(!controller && gameState == STATE_MENU){init_gamepad();}

    if(!controller || (gameState != STATE_PLAY && gameState != STATE_MENU) ||
       (gameState == STATE_PLAY && gamepadPlayer == NO_PLAYER)){
        //nobody is holding the sticks
        padLeftX = 0; padLeftY = 0; padRightX = 0; padRightY = 0;
        padRun = 0;
        return;
    }

    //in the menu the gamepad picks its own player's skin and starts the game
    if(gameState == STATE_MENU){
        padPrevSkin = SDL_GameControllerGetButton(
            controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        padNextSkin = SDL_GameControllerGetButton(
            controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        padStart = SDL_GameControllerGetButton(
            controller, SDL_CONTROLLER_BUTTON_START);

        if(padPrevSkin && !padPrevSkinPrevious){menu_skin(gamepadPlayer, -1);}
        if(padNextSkin && !padNextSkinPrevious){menu_skin(gamepadPlayer, 1);}
        if(padStart && !padStartPrevious){menu_play();}

        padPrevSkinPrevious = padPrevSkin;
        padNextSkinPrevious = padNextSkin;
        padStartPrevious = padStart;
        return;
    }

    Player *p = &player[gamepadPlayer];

    Sint16 lx = SDL_GameControllerGetAxis(
        controller, SDL_CONTROLLER_AXIS_LEFTX);
    Sint16 ly = SDL_GameControllerGetAxis(
        controller, SDL_CONTROLLER_AXIS_LEFTY);
    Sint16 rx = SDL_GameControllerGetAxis(
        controller, SDL_CONTROLLER_AXIS_RIGHTX);
    Sint16 ry = SDL_GameControllerGetAxis(
        controller, SDL_CONTROLLER_AXIS_RIGHTY);


    padLeftX = lx / 32767.0f;
    padLeftY = ly / 32767.0f;
    padRightX = rx / 32767.0f;
    padRightY = ry / 32767.0f;

    if(fabs(padLeftX) < deadzone){padLeftX = 0;}
    if(fabs(padLeftY) < deadzone){padLeftY = 0;}
    if(fabs(padRightX) < deadzone){padRightX = 0;}
    if(fabs(padRightY) < deadzone){padRightY = 0;}

    padShoot = SDL_GameControllerGetButton(
        controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);

    padInteract = SDL_GameControllerGetButton(
        controller, SDL_CONTROLLER_BUTTON_A);

    padReload = SDL_GameControllerGetButton(
        controller, SDL_CONTROLLER_BUTTON_X);
    
    Sint16 trigger = SDL_GameControllerGetAxis(
    controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);

    padRun = trigger > 8000;
    
    //the gun only goes off if there was a bullet to fire: not empty, not reloading
    if(padShoot && !padShootPrevious && create_bullet(p)){
        alSourcePlay(weaponSoundSource[1]);
        weapon_fire(p);

    }

    //open doors, same as E on the keyboard
    if(padInteract && !padInteractPrev){
        player_interact(p);
    }

    //reload, same as R on the keyboard
    if(padReload && !padReloadPrev){
        weapon_reload(p);
    }


    padShootPrevious = padShoot;
    padInteractPrev = padInteract;
    padReloadPrev = padReload;

    player_rotate(p, -padRightX * 1.0f);
    player_pitch(p, -padRightY * 7.0f);

}


void SpecialDown(int key, int x, int y){
    if (key == GLUT_KEY_SHIFT_L || key == GLUT_KEY_SHIFT_R) Keys.shift = 1;

    //in the menu the arrows pick the keyboard player's skin
    if (gameState == STATE_MENU){
        if (key == GLUT_KEY_LEFT) {menu_skin(keyboardPlayer, -1);}
        if (key == GLUT_KEY_RIGHT) {menu_skin(keyboardPlayer, 1);}
    }
}

void SpecialUp(int key, int x, int y){
    if (key == GLUT_KEY_SHIFT_L || key == GLUT_KEY_SHIFT_R) Keys.shift = 0;
}


void ButtonDown(unsigned char key, int x, int y){

    if (key == 'a' || key == 'A'){Keys.a = 1;}
    if (key == 'd' || key == 'D'){Keys.d = 1;}
    if (key == 'w' || key == 'W'){Keys.w = 1;}
    if (key == 's' || key == 'S'){Keys.s = 1;}
    if ((key == 'e' || key == 'E') && keyboardPlayer != NO_PLAYER){ //open doors
        player_interact(&player[keyboardPlayer]);
    }
    if ((key == 'r' || key == 'R') && keyboardPlayer != NO_PLAYER && gameState == STATE_PLAY){ //reload
        weapon_reload(&player[keyboardPlayer]);
    }

    //esc goes to the menu's start screen. Inside the menu the menu reads the keys itself
    if(gameState == STATE_MENU){menu_key(key);}
    else if(key == 27){menu_open();}

    //quickly set current texture to empty
    if(key == 'q'){currrentTexture = 0;}
    //spacebar to return 2d edit view
    if(key == 32){gameState = STATE_EDITOR;}
    
    
    
    glutPostRedisplay();
}

void ButtonUp(unsigned char key, int x, int y){
    if (key == 'a' || key == 'A'){Keys.a = 0;}
    if (key == 'd' || key == 'D'){Keys.d = 0;}
    if (key == 'w' || key == 'W'){Keys.w = 0;}
    if (key == 's' || key == 'S'){Keys.s = 0;}
    glutPostRedisplay();
}


void mouse(int button, int state, int x, int y){
    if(gameState == STATE_MENU){
        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN){menu_click(x, y);}
    }else if(gameState == STATE_EDITOR){
        //Add to array
        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
        {
            // mouse click add, texture
            addTextures(x, y);


            //click over buttons
            // printf("x:%d, y:%d\n", x, y); //for check
            if(x/8 >= 223){
                if(y/8 < 16 + 8 * 0){currrentTexture++; if(currrentTexture > 34){currrentTexture = 0;} } //next texture
                else if(y/8 >= 16 + 8 * 0 && y/8 < 24 + 8 * 0 ) { if(buttonState > 0) {buttonState = 0;} else {buttonState = 1; } printf("Save\n");}
                else if(y/8 >= 16 + 8 * 1 && y/8 < 24 + 8 * 1 ) { if(buttonState > 0) {buttonState = 0;} else {buttonState = 2; } printf("Load\n");}
                else if(y/8 >= 16 + 8 * 2 && y/8 < 24 + 8 * 2 ) { if(buttonState > 0) {buttonState = 0;} else {buttonState = 3; } printf("Player Rotate\n");}
                else if(y/8 >= 16 + 8 * 3 && y/8 < 24 + 8 * 3 ) { if(buttonState > 0) {buttonState = 0;} else {buttonState = 4; } printf("Add Enemy\n");}
                else if(y/8 >= 16 + 8 * 4 && y/8 < 24 + 8 * 4 ) { if(buttonState > 0) {buttonState = 0;} else {buttonState = 5; } printf("View Walls\n");}
                else if(y/8 >= 16 + 8 * 5 && y/8 < 24 + 8 * 5 ) { if(buttonState > 0) {buttonState = 0;} else {buttonState = 6; } printf("View Floors\n");}
                else if(y/8 >= 16 + 8 * 6 && y/8 < 24 + 8 * 6 ) { if(buttonState > 0) {buttonState = 0;} else {buttonState = 7; } printf("View Ceiling\n");}
                else if(y/8 >= 16 + 8 * 7 && y/8 < 24 + 8 * 7 ) { if(buttonState > 0) {buttonState = 0;} else {buttonState = 8; } printf("Play The Game\n");}
            
                if(buttonState == 1){save();} //save
                if(buttonState == 2){load_data(); load_maze();} // load
                if(buttonState == 3){ player[0].pa += 45; if(player[0].pa > 359){player[0].pa -= 360;} player[0].pdx = cos(degToRad(player[0].pa)); player[0].pdy = -sin(degToRad(player[0].pa)); } //rotate player by 45 degrees
                if(buttonState == 4){
                    int s = numSprite;
                    sp[s].type = 3; sp[s].state = 1; sp[s].map = 2; sp[s].x = numSprite*32; sp[s].y = 1*32; sp[s].z = 20; //add enemy
                    sp[s].hp = ENEMY_MAX_HP; sp[s].atk_timer = 0.0f;
                    sp[s].r = 255; sp[s].g = 0; sp[s].b = 0;
                    numSprite++;
                    enemyCount++;
                } 
                if(buttonState == 5){currentMap = 0;} // view walls
                if(buttonState == 6){currentMap = 1;} //view floors
                if(buttonState == 7){currentMap = 2;} // view ceiling
                if(buttonState == 8){gameState = STATE_LOAD;} //start the game
            }
        }
        if(button == GLUT_LEFT_BUTTON && state == GLUT_UP){
        //toggle buttons
        if (x/8 >= 104) {buttonState = 0;}
            
        }


        //right button down
        if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN){
            //previous texture
            if(x/8 >= 104 && y/8 < 16){currrentTexture--; if(currrentTexture < 0){currrentTexture = 34;} }


            //convert mouse to grid
            int mx = x*64/6/8;
            int my = y*64/6/8;

            //select player
            if(mx + 10 > player[0].px && mx - 10 < player[0].px && my + 10 > player[0].py && my - 10 < player[0].py){dragItem = 1;}

            //check all sprites if selected
            for (int i = 0; i < numSprite; i++)
            {
                if(mx + 10 > sp[i].x && mx - 10 < sp[i].x && my + 10 > sp[i].y && my - 10 < sp[i].y){dragItem = i + 10; break;}
            }
            
        }
        //right button up
        if (button == GLUT_RIGHT_BUTTON && state == GLUT_UP){dragItem = 0;}
    }else if(gameState == STATE_PLAY && keyboardPlayer != NO_PLAYER){

        //the gun only goes off if there was a bullet to fire: not empty, not reloading
        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN && create_bullet(&player[keyboardPlayer])){
            alSourcePlay(weaponSoundSource[1]);
            weapon_fire(&player[keyboardPlayer]);
            
            
        }
    }
    
}

void MouseLook(int x, int y){
    if(gameState == STATE_PLAY && keyboardPlayer != NO_PLAYER){
        if (x == centerX && y == centerY) return;

        delta_x = centerX - x;
        delta_y = centerY - y;
        player_pitch(&player[keyboardPlayer], delta_y * pitch_sens);
        player_rotate(&player[keyboardPlayer], delta_x * sensitivity);
        glutWarpPointer(centerX, centerY);
    }else if(gameState == STATE_MENU){
        menu_hover(x, y);
    }
    
    
    // glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void MouseMove(int x, int y){
    if(gameState == STATE_EDITOR) { //player
        if(dragItem == 1){
            player[0].px = x * 64/6/8;
            player[0].py = y * 64/6/8;
        }
        //move sprites
        else if (dragItem > 1)
        {
            sp[dragItem - 10].x = x *64/6/8;
            sp[dragItem - 10].y = y *64/6/8;
        }
        else if(dragItem == 0){
            addTextures(x, y);
        }
        
        glutPostRedisplay();
    }else if(gameState == STATE_PLAY && keyboardPlayer != NO_PLAYER){
        if (x == centerX && y == centerY) return;

        delta_x = centerX - x;
        delta_y = centerY - y;
        player_pitch(&player[keyboardPlayer], delta_y * pitch_sens);
        player_rotate(&player[keyboardPlayer], delta_x * sensitivity);
        glutWarpPointer(centerX, centerY);
    }
    
    
}



