#include <math.h>
#include <stdio.h>

#include "player.h"
#include "game.h"
#include "../level/map.h"
#include "../input/input.h"
#include "../renderer/raycaster.h"

Player player = {
    .px = 0,
    .py = 0,
    .speed = 0.2f,
    .hp = 100
};
float dt; 
float CS, SN;

static int move_up = 1;
static int move_down = 0;

//PLAYER



float degToRad(float a) { return a*M_PI/180.0;}
float FixAng(float a){ if(a>359){ a-=360;} if(a<0){ a+=360;} return a;}

void player_bob(float delta_time){
    int keyboardWalking = (Keys.w || Keys.s || Keys.a || Keys.d);
    int gamepadWalking =(fabsf(padLeftX) > 0.15f ||fabsf(padLeftY) > 0.15f);
    float sens;
    int walking = keyboardWalking || gamepadWalking;
    if (walking){
        if(player.speed == 0.2f){
            sens = 0.028f;
        }else{
            sens = 0.04f;
        }
        if (move_up){
            camZ +=delta_time * sens;
        }
        else if(move_down){
            camZ -=delta_time * sens;
        }
        
        if(camZ >= 2.5f){
            move_up = 0;
            move_down = 1;
        }else if(camZ <= -2.5f){
            move_up = 1;
            move_down = 0;
    }
    }
}

int blockedByEnemy(float x, float y){
    for (int i = 0; i < numSprite; i++){
        if (sp[i].type != 3 || sp[i].state != 1) continue;

        float newDx = x - sp[i].x,  newDy = y - sp[i].y;   // distance after the move
        float oldDx = player.px - sp[i].x, oldDy = player.py - sp[i].y;  // distance now

        float newDist = newDx*newDx + newDy*newDy;
        float oldDist = oldDx*oldDx + oldDy*oldDy;

        if (newDist < ENEMY_BODY*ENEMY_BODY && newDist < oldDist) return 1;
    }
    return 0;
}


void player_rotate(float amount)
{
    player.pa += amount;
    player.pa = FixAng(player.pa);

    player.pdx = cos(degToRad(player.pa));
    player.pdy = -sin(degToRad(player.pa));

    player.sdx = cos(degToRad(player.pa - 90));
    player.sdy = -sin(degToRad(player.pa - 90));
}



void player_move(){
    dt = frame_time_ms > 60 ? 60 : frame_time_ms;

    float mx = 0;
    float my = 0;
    if(Keys.a == 1){mx -= player.sdx; my -= player.sdy;}
    if(Keys.d == 1){mx += player.sdx; my += player.sdy;}
    if(Keys.w == 1){mx += player.pdx; my += player.pdy;}
    if(Keys.s == 1){mx -= player.pdx; my -= player.pdy;}
    // if (fabsf(padLeftX) > 0.1f || fabsf(padLeftY) > 0.1f) {
    //     printf("LX: %.2f | LY: %.2f\n", padLeftX, padLeftY);
    // }
    mx += padLeftX * player.sdx;
    my += padLeftX * player.sdy;
    
    mx -= padLeftY * player.pdx;
    my -= padLeftY * player.pdy;

    


    float len = sqrtf(mx * mx + my * my);
    if(len < 0.0001f){
        return;
    }
    mx /= len; my /= len;

    int run = Keys.shift || padRun;
    player.speed = run ? 0.27f : 0.2f;
    float dx = mx * player.speed * dt;
    float dy = my * player.speed * dt;


    int xo = (mx < 0) ? -15 : 15;
    int yo = (my < 0) ? -15 : 15;
    int cellX = (int)(player.px + xo) / 64;
    int cellY = (int)(player.py + yo) / 64;

    if(map.walls[(int)(player.py / 64) * map.width + cellX] == 0 && !blockedByEnemy(player.px + dx, player.py)) { player.px += dx;}
    if(map.walls[cellY * map.width + (int)(player.px / 64)] == 0 && !blockedByEnemy(player.px, player.py + dy)) { player.py += dy;}
    
    
}

