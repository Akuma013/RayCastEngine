#include <stdlib.h>

#include "path.h"
#include "map.h"
#include "../game/player.h"

/* ---- enemy pathfinding -------------------------------------------------
 * A breadth first search, run backwards. Instead of searching from every
 * enemy to the player, the map is flooded once from the player's cell.
 * After that every open cell knows how many steps it is away from that
 * player (pathSteps), and an enemy standing anywhere finds its way by
 * walking to a neighbour cell with a smaller number. One flood per player
 * serves every enemy, there is no search per enemy.
 *
 * Every step on the grid costs the same, so breadth first already gives
 * the shortest way; A* would only pay off for one enemy on a much bigger
 * map. Steps go up, down, left and right only, so a path never cuts a
 * corner through a wall.
 *
 * The flood is redone every frame (path_update). It is 455 cells on the
 * 35x13 map, and it means an opened door is a way through straight away.
 */
static int *pathSteps[MAX_PLAYERS];     // per player: steps from every cell, PATH_NONE where there is no way
static int *pathQueue;                  // cells waiting to be looked at during a flood
static int pathCells = 0;               // how many cells the arrays above are for

//the four neighbours of a cell: up, right, down, left
static const int stepX[4] = { 0, 1, 0, -1 };
static const int stepY[4] = { -1, 0, 1, 0 };


//index into the map of the cell x,y (world units) is in, -1 outside the map
static int cell_at(float x, float y){
    int cx = (int)x >> 6, cy = (int)y >> 6;
    if(x < 0 || y < 0 || cx >= map.width || cy >= map.height){return -1;}
    return cy * map.width + cx;
}

//(re)allocate the arrays when the map changed size, returns 0 if there is no memory
static int path_resize(){
    int cells = map.width * map.height;
    if(cells <= 0 || map.walls == NULL){return 0;}
    if(cells == pathCells){return 1;}

    pathCells = 0;
    free(pathQueue);
    pathQueue = malloc(cells * sizeof(*pathQueue));
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        free(pathSteps[i]);
        pathSteps[i] = malloc(cells * sizeof(*pathSteps[i]));
    }

    if(pathQueue == NULL){return 0;}
    for (int i = 0; i < MAX_PLAYERS; i++){if(pathSteps[i] == NULL){return 0;}}

    pathCells = cells;
    return 1;
}

//breadth first search outwards from one player
static void path_flood(const Player *p){
    int *steps = pathSteps[p - player];
    int head = 0, tail = 0;

    for (int i = 0; i < pathCells; i++){steps[i] = PATH_NONE;}

    int start = cell_at(p->px, p->py);
    if(start < 0){return;}

    steps[start] = 0;
    pathQueue[tail++] = start;

    while (head < tail)
    {
        int cell = pathQueue[head++];
        int cx = cell % map.width, cy = cell / map.width;

        for (int d = 0; d < 4; d++)
        {
            int nx = cx + stepX[d], ny = cy + stepY[d];
            if(nx < 0 || nx >= map.width || ny < 0 || ny >= map.height){continue;}

            int next = ny * map.width + nx;
            if(map.walls[next] != 0 || steps[next] != PATH_NONE){continue;} //wall, or already reached by a shorter way

            steps[next] = steps[cell] + 1;
            pathQueue[tail++] = next;
        }
    }
}

void path_update(void){
    if(!path_resize()){return;}
    for (int i = 0; i < numPlayers; i++){path_flood(&player[i]);}
}

int path_steps(const Player *p, float x, float y){
    int cell = cell_at(x, y);
    if(cell < 0 || cell >= pathCells){return PATH_NONE;}
    return pathSteps[p - player][cell];
}

/* The player with the shortest way to x,y through the maze, which is not
 * always the one that is closest in a straight line. Two players the same
 * number of steps away: the closer one wins. */
Player *path_target(float x, float y){
    Player *target = NULL;
    int targetSteps = 0;
    float targetDist = 0;

    for (int i = 0; i < numPlayers; i++)
    {
        int steps = path_steps(&player[i], x, y);
        if(steps == PATH_NONE){continue;}

        float dx = player[i].px - x, dy = player[i].py - y;
        float dist = dx*dx + dy*dy;

        if(target == NULL || steps < targetSteps || (steps == targetSteps && dist < targetDist)){
            target = &player[i];
            targetSteps = steps;
            targetDist = dist;
        }
    }
    return target;
}

/* Where something standing at x,y should walk to get to player p.
 * In the player's own cell or the one next to it that is the player: the
 * straight line between two neighbouring cells never crosses a wall. Any
 * further away it is the middle of the next cell on the way. With no way
 * at all it is the player too, so the caller walks straight at them like
 * enemies did before there was pathfinding. */
void path_waypoint(const Player *p, float x, float y, float *goalX, float *goalY){
    *goalX = p->px;
    *goalY = p->py;

    int steps = path_steps(p, x, y);
    if(steps == PATH_NONE || steps <= 1){return;}

    int cx = (int)x >> 6, cy = (int)y >> 6;
    for (int d = 0; d < 4; d++)
    {
        int nx = cx + stepX[d], ny = cy + stepY[d];
        if(nx < 0 || nx >= map.width || ny < 0 || ny >= map.height){continue;}

        if(pathSteps[p - player][ny * map.width + nx] == steps - 1){
            *goalX = (nx + 0.5f) * mapS;
            *goalY = (ny + 0.5f) * mapS;
            return;
        }
    }
}
