#ifndef SPRITES_H
#define SPRITES_H

#define SPRITE_WIDTH 32
#define SPRITE_HEIGHT 32

#define ENEMY_WIDTH 64
#define ENEMY_HEIGHT 64

#define ENEMY_SPEED 0.12f

#include "../game/player.h"

void drawSprite(const Player *p);
void sprite_update();


#endif