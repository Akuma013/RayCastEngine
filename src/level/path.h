#ifndef PATH_H
#define PATH_H

#include "../game/player.h"

#define PATH_NONE -1    // there is no way from here to that player

void path_update(void);                                 // once a frame, before the enemies move
int path_steps(const Player *p, float x, float y);      // cells to walk from x,y to player p, or PATH_NONE
Player *path_target(float x, float y);                  // the player x,y can reach soonest, NULL if it can reach nobody
void path_waypoint(const Player *p, float x, float y, float *goalX, float *goalY);  // where to walk next to get to p

#endif
