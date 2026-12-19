#include <math.h>
#include <float.h>
#include <stdio.h>

#include "player.h"
#include "game.h"
#include "../level/map.h"
#include "../input/input.h"
#include "../audio/audio.h"

Player player[MAX_PLAYERS] = {
    { .px = 0, .py = 0, .speed = 0.2f, .hp = 100, .sp = STAMINA_MAX, .bob_up = 1, .skin = 0 },
    { .px = 0, .py = 0, .speed = 0.2f, .hp = 100, .sp = STAMINA_MAX, .bob_up = 1, .skin = 4 },
};
int numPlayers = 1;

float dt;
float CS, SN;

//PLAYER



float degToRad(float a) { return a*M_PI/180.0;}
float FixAng(float a){ if(a>359){ a-=360;} if(a<0){ a+=360;} return a;}

/* Is this player being walked right now? Only looks at the device that
 * drives them: in single player that is the keyboard and the gamepad
 * together, in co-op it is one or the other. */
int player_walking(const Player *p){
    int id = (int)(p - player);
    int keyboardWalking = (id == keyboardPlayer) && (Keys.w || Keys.s || Keys.a || Keys.d);
    int gamepadWalking = (id == gamepadPlayer) && (fabsf(padLeftX) > 0.15f ||fabsf(padLeftY) > 0.15f);
    return keyboardWalking || gamepadWalking;
}

void player_bob(float delta_time){
    for (int i = 0; i < numPlayers; i++)
    {
        Player *p = &player[i];
        float sens;
        if (player_walking(p)){
            if(p->speed == 0.2f){
                sens = 0.028f;
            }else{
                sens = 0.04f;
            }
            if (p->bob_up){
                p->camZ +=delta_time * sens;
            }
            else{
                p->camZ -=delta_time * sens;
            }

            if(p->camZ >= 2.5f){
                p->bob_up = 0;
            }else if(p->camZ <= -2.5f){
                p->bob_up = 1;
            }
        }
    }
}

int blockedByEnemy(const Player *p, float x, float y){
    for (int i = 0; i < numSprite; i++){
        if (sp[i].type != 3 || sp[i].state != 1) continue;

        float newDx = x - sp[i].x,  newDy = y - sp[i].y;   // distance after the move
        float oldDx = p->px - sp[i].x, oldDy = p->py - sp[i].y;  // distance now

        float newDist = newDx*newDx + newDy*newDy;
        float oldDist = oldDx*oldDx + oldDy*oldDy;

        if (newDist < ENEMY_BODY*ENEMY_BODY && newDist < oldDist) return 1;
    }
    return 0;
}

/* The player closest to a point in the world. Enemies use it to pick who
 * to chase, the audio uses it to pick who hears a sound. With one player
 * it is always that player. */
Player *nearest_player(float x, float y){
    Player *nearest = &player[0];
    float nearestDist = FLT_MAX;

    for (int i = 0; i < numPlayers; i++)
    {
        float dx = player[i].px - x, dy = player[i].py - y;
        float dist = dx*dx + dy*dy;
        if (dist < nearestDist){
            nearestDist = dist;
            nearest = &player[i];
        }
    }
    return nearest;
}


void player_rotate(Player *p, float amount)
{
    p->pa += amount;
    p->pa = FixAng(p->pa);

    p->pdx = cos(degToRad(p->pa));
    p->pdy = -sin(degToRad(p->pa));

    p->sdx = cos(degToRad(p->pa - 90));
    p->sdy = -sin(degToRad(p->pa - 90));
}

//open the door in front of the player
void player_interact(Player *p){
    if (sp[0].state != 0) {return;}

    int xo = 0; if (p->pdx < 0) {xo = -25;} else {xo = 25;}
    int yo = 0; if (p->pdy < 0) {yo = -25;} else {yo = 25;}
    int ipx_add_xo = (p->px + xo) / 64;
    int ipy_add_yo = (p->py + yo) / 64;
    if (map.walls[ipy_add_yo * map.width + ipx_add_xo] == 4) {
        map.walls[ipy_add_yo * map.width + ipx_add_xo] = 0;

        // Find the center of the door tile
        float doorX = (ipx_add_xo * 64.0f + 32.0f) / 64.0f;
        float doorY = (ipy_add_yo * 64.0f + 32.0f) / 64.0f;
        updateDoorSound(doorX, doorY);
    }
}



void player_move(Player *p){
    dt = frame_time_ms > 60 ? 60 : frame_time_ms;

    //which devices drive this player
    int id = (int)(p - player);
    int keyboard = (id == keyboardPlayer);
    int gamepad = (id == gamepadPlayer);

    float mx = 0;
    float my = 0;
    if(keyboard){
        if(Keys.a == 1){mx -= p->sdx; my -= p->sdy;}
        if(Keys.d == 1){mx += p->sdx; my += p->sdy;}
        if(Keys.w == 1){mx += p->pdx; my += p->pdy;}
        if(Keys.s == 1){mx -= p->pdx; my -= p->pdy;}
    }
    // if (fabsf(padLeftX) > 0.1f || fabsf(padLeftY) > 0.1f) {
    //     printf("LX: %.2f | LY: %.2f\n", padLeftX, padLeftY);
    // }
    if(gamepad){
        mx += padLeftX * p->sdx;
        my += padLeftX * p->sdy;

        mx -= padLeftY * p->pdx;
        my -= padLeftY * p->pdy;
    }




    float len = sqrtf(mx * mx + my * my);

    //running: the run key, while actually going somewhere, and only with breath left
    int run = ((keyboard && Keys.shift) || (gamepad && padRun)) && len >= 0.0001f && !p->tired;

    if(run){
        p->sp -= STAMINA_DRAIN * dt;
        if(p->sp <= 0){p->sp = 0; p->tired = 1;}
    }else{
        //standing, walking or out of breath: it comes back by itself
        p->sp += STAMINA_REGEN * dt;
        if(p->sp > STAMINA_MAX){p->sp = STAMINA_MAX;}
        if(p->sp >= STAMINA_RECOVER){p->tired = 0;}
    }

    if(len < 0.0001f){
        return;
    }
    mx /= len; my /= len;

    p->speed = run ? 0.27f : 0.2f;
    float dx = mx * p->speed * dt;
    float dy = my * p->speed * dt;


    int xo = (mx < 0) ? -15 : 15;
    int yo = (my < 0) ? -15 : 15;
    int cellX = (int)(p->px + xo) / 64;
    int cellY = (int)(p->py + yo) / 64;

    if(map.walls[(int)(p->py / 64) * map.width + cellX] == 0 && !blockedByEnemy(p, p->px + dx, p->py)) { p->px += dx;}
    if(map.walls[cellY * map.width + (int)(p->px / 64)] == 0 && !blockedByEnemy(p, p->px, p->py + dy)) { p->py += dy;}


}

