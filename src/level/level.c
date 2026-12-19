#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <pthread.h>
#include <semaphore.h>

#include "level.h"
#include "path.h"
#include "../game/game.h"
#include "../game/player.h"

int level_enm_count = 0;

int stackSize = 0;

// Directions: 0 = UP, 1 = RIGHT, 2 = DOWN, 3 = LEFT
int dr[] = { -1, 0, 1, 0 };
int dc[] = { 0, 1, 0, -1 };



/* ---- where the enemies of a level spawn ---------------------------------
 * Every enemy is placed by its own spawner thread. All of them run at the
 * same time and all of them want the same thing: an empty block.
 *
 * "Is this block empty? Then it is mine" is the critical section. Without
 * protection two spawners can both look at the same block, both see it
 * empty and both take it, and two enemies end up on one block. blockLock
 * is a binary semaphore around exactly that check-and-take, so only one
 * spawner at a time can be inside it.
 *
 * The threads are kept away from the rest of the game on purpose. They do
 * not touch sp[], the map or the players, and they do not call rand().
 * spawn_enemies() does the rest itself:
 *   1. mark_blocks()   fills blockFree: which blocks are empty
 *   2. spawner threads each take one block out of blockFree (the semaphore)
 *   3. pthread_join    waits for all of them
 *   4. the enemies are put on the blocks that were taken
 * So the only data two threads ever share is blockFree, and that is the
 * one thing the semaphore guards.
 */
#define SPAWN_MAX         16    /* most enemies (= spawner threads) one level starts with */
#define SPAWN_SAFE_BLOCKS 3     /* nothing spawns this close to a player, in blocks       */
#define SPAWN_TRIES       200   /* random blocks one spawner tries before it gives up     */

static unsigned char *blockFree;    // one per block of the map: 1 = empty, an enemy may spawn here
static int blockCount = 0;
static sem_t blockLock;             // guards blockFree
static int blockLockReady = 0;

typedef struct
{
    pthread_t thread;
    int started;        // 1 = the thread runs and has to be joined
    unsigned int seed;  // its own random numbers, see spawner_random()
    int block;          // result: the block it took, -1 if it found none
}Spawner;


/* rand() cannot be used in the spawner threads: it keeps one hidden state
 * that is either shared by all threads or, on Windows, started over in
 * every new thread, which would make every spawner roll the same blocks.
 * So every spawner gets a seed from spawn_enemies() and counts on from it. */
static int spawner_random(Spawner *s){
    s->seed = s->seed * 1103515245u + 12345u;
    return (int)((s->seed >> 8) & 0x7fffff);
}

//what one spawner thread does: roll random blocks until one of them is empty, and take it
static void *spawner_run(void *arg){
    Spawner *s = arg;

    for (int tries = 0; tries < SPAWN_TRIES && s->block < 0; tries++)
    {
        int block = spawner_random(s) % blockCount;

        sem_wait(&blockLock);       //---- critical section: look and take in one go
        if(blockFree[block]){
            blockFree[block] = 0;
            s->block = block;
        }
        sem_post(&blockLock);       //---- end of critical section
    }
    return NULL;
}

/* Fills blockFree for the level that was just built, returns how many
 * blocks are empty. A block is empty when
 *   - it is not a wall,
 *   - no living enemy stands on it (the level file can bring its own),
 *   - no player is within SPAWN_SAFE_BLOCKS of it, and
 *   - there is a way from it to a player (need_path). A few open blocks of
 *     a maze are walled in on all sides, an enemy in there could never
 *     get out.
 * Runs before the spawners start, so it can read the map and the sprites
 * freely. */
static int mark_blocks(int need_path){
    int blocks = map.width * map.height;
    int empty = 0;
    if(blocks <= 0 || map.walls == NULL){return 0;}

    if(blocks != blockCount){
        free(blockFree);
        blockFree = malloc(blocks);
        blockCount = (blockFree == NULL) ? 0 : blocks;
        if(blockFree == NULL){return 0;}
    }

    for (int b = 0; b < blocks; b++)
    {
        int bx = b % map.width, by = b / map.width;

        blockFree[b] = (map.walls[b] == 0);
        if(need_path && path_target((bx + 0.5f) * mapS, (by + 0.5f) * mapS) == NULL){blockFree[b] = 0;}

        for (int i = 0; i < numPlayers && blockFree[b]; i++)
        {
            int px = (int)player[i].px >> 6, py = (int)player[i].py >> 6;
            if(abs(bx - px) <= SPAWN_SAFE_BLOCKS && abs(by - py) <= SPAWN_SAFE_BLOCKS){blockFree[b] = 0;}
        }
    }

    for (int s = 0; s < numSprite; s++)
    {
        if(sp[s].type != 3 || sp[s].state != 1){continue;}
        int bx = (int)sp[s].x >> 6, by = (int)sp[s].y >> 6;
        if(bx >= 0 && bx < map.width && by >= 0 && by < map.height){blockFree[by * map.width + bx] = 0;}
    }

    for (int b = 0; b < blocks; b++){empty += blockFree[b];}
    return empty;
}

/* Called when a level is built, after the maze is loaded and the players
 * stand on their start (restore()), so "near a player" means near where
 * they really are. */
void spawn_enemies(){
    Spawner spawner[SPAWN_MAX];

    //delete previously generated enemies
    numSprite-= level_enm_count;
    enemyCount -= level_enm_count;
    // generate new random number of enemies
    level_enm_count = rand() % (currentLevel + 1) + 3;
    int num_of_enemies = level_enm_count;
    if(num_of_enemies > SPAWN_MAX){num_of_enemies = SPAWN_MAX;}
    level_enm_count = 0;    //counted again below: only the ones that really get a block

    //which blocks are empty. No way worked out to any block at all (out of memory): do without that rule
    path_update();
    if(mark_blocks(1) == 0 && mark_blocks(0) == 0){return;}

    if(!blockLockReady){
        if(sem_init(&blockLock, 0, 1) != 0){return;}    // 1 = one spawner at a time
        blockLockReady = 1;
    }

    //start them all, then wait for them all
    for (int i = 0; i < num_of_enemies; i++)
    {
        spawner[i].seed = ((unsigned int)rand() << 16) ^ (unsigned int)rand() ^ (unsigned int)i;
        spawner[i].block = -1;
        spawner[i].started = (pthread_create(&spawner[i].thread, NULL, spawner_run, &spawner[i]) == 0);

        //no thread to be had: do its work right here, the result is the same
        if(!spawner[i].started){spawner_run(&spawner[i]);}
    }
    for (int i = 0; i < num_of_enemies; i++)
    {
        if(spawner[i].started){pthread_join(spawner[i].thread, NULL);}
    }

    //all threads are done: now it is safe to touch the sprites
    for (int i = 0; i < num_of_enemies; i++)
    {
        if(spawner[i].block < 0){continue;}             //the map had no empty block left for this one
        if(numSprite + 2 > MAX_SPRITES){break;}         //an enemy and its key need two slots

        float pos_x = (float)(spawner[i].block % map.width + 0.5f) * mapS;
        float pos_y = (float)(spawner[i].block / map.width + 0.5f) * mapS;

        int s = numSprite;
        sp[s].type = 3; sp[s].state = 1; sp[s].map = 2; sp[s].x = pos_x; sp[s].y = pos_y; sp[s].z = 20; // enemy
        sp[s].hp = ENEMY_MAX_HP; sp[s].atk_timer = 0.0f;
        sp[s].r = 255; sp[s].g = 0; sp[s].b = 0;
        numSprite++;
        enemyCount++;
        level_enm_count++;

        sp[s+1].type = 1; sp[s+1].state = 1; sp[s+1].map = 0; sp[s+1].x = pos_x; sp[s+1].y = pos_y; sp[s+1].z = 20; // key 
        sp[s].r = 255; sp[s].g = 255; sp[s].b = 0;
        numSprite++;
    }
    
}
// Initialize the maze
void initialize(Cell cells[ROWS][COLS], Position stack[ROWS*COLS], int maze[MAZE_HEIGHT][MAZE_WIDTH])
{

    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            cells[r][c].visited = 0;
        }
    }

    // Fill with wall texture
    int rand_wall = rand() % 3;
    for (int r = 0; r < MAZE_HEIGHT; r++)
    {
        for (int c = 0; c < MAZE_WIDTH; c++)
        {
            maze[r][c] = wall_vec[rand_wall] + (rand() % 2);
        }
    }

    stackSize = 0;
}


// Check whether a cell is valid and unvisited
int valid_cell(int row, int col, Cell cells[ROWS][COLS])
{
    if (row < 0 || row >= ROWS)
        return 0;

    if (col < 0 || col >= COLS)
        return 0;

    if (cells[row][col].visited)
        return 0;

    return 1;
}


// Shuffle directions to make the maze random
void shuffle_directions(int directions[4])
{ 
    for (int i = 3; i > 0; i--)
    {
        int j = rand() % (i + 1);

        int temp = directions[i];
        directions[i] = directions[j];
        directions[j] = temp;
    }
}


// Generate the maze using DFS
void generate_maze(void)
{
    if (map.width % 2 == 0 || map.height % 2 == 0) {
        printf("ERROR: maze generator requires odd mapX/mapY (got %d x %d)\n", map.width, map.height);
        return;
    }   
    // Original logical maze cells
    Cell cells[ROWS][COLS];

    // Final 0/1 maze
    // 1 = wall, 0 = walkable
    int maze[MAZE_HEIGHT][MAZE_WIDTH];

    // DFS stack
    Position stack[ROWS * COLS];

    initialize(cells, stack, maze);
    
    // Start DFS at cell (0, 0)
    cells[0][0].visited = 1;

    stack[stackSize].row = 0;
    stack[stackSize].col = 0;
    stackSize++;

    while (stackSize > 0)
    {
        // The current cell is the top of the stack
        Position current = stack[stackSize - 1];

        // Start with all four directions
        int directions[4] = { 0, 1, 2, 3 };

        // Randomize the direction order
        shuffle_directions(directions);

        // Used to check if an unvisited neighbor was found
        int found = 0;

        // Look for an unvisited neighboring cell
        for (int i = 0; i < 4; i++)
        {
            int direction = directions[i];

            int nextRow = current.row + dr[direction];
            int nextCol = current.col + dc[direction];

            if (valid_cell(nextRow, nextCol, cells))
            {
                // Mark the new cell as visited
                cells[nextRow][nextCol].visited = 1;

                // Convert logical coordinates to matrix coordinates
                int r1 = current.row * 2 + 1;
                int c1 = current.col * 2 + 1;

                int r2 = nextRow * 2 + 1;
                int c2 = nextCol * 2 + 1;

                // Open the current cell
                maze[r1][c1] = 0;

                // Open the next cell
                maze[r2][c2] = 0;

                // Open the wall between the two cells
                int wallRow = (r1 + r2) / 2;
                int wallCol = (c1 + c2) / 2;

                maze[wallRow][wallCol] = 0;

                // Push the new cell onto the DFS stack
                stack[stackSize].row = nextRow;
                stack[stackSize].col = nextCol;
                stackSize++;

                found = 1;

                break;
            }
        }

        // If no neighbor was found, backtrack
        if (!found)
        {
            stackSize--;
        }
    }

    int remove_wall_count = 35;

    while (remove_wall_count > 0)
    {
        int wall_index = rand() % (map.width * map.height - 2 * map.width) + map.width;
        if(wall_index % map.width != 0 && (wall_index + 1) % map.width != 0 &&
        maze[wall_index / map.width][wall_index % map.width] > 0){
        
            maze[wall_index / map.width][wall_index % map.width] = 0;    
            remove_wall_count--;
        }
        
    }

    //create perimeter
    int rand_floor = rand() % 7;
    int rand_ceil = rand() % 4;
    int x, y;
    for(y = 0; y < map.height; y++){
        for(x = 0; x < map.width; x++){
            // if(x == 0 || x == mapX - 1 || y == 0 || y == mapY - 1){mapW[y*mapX + x] = 2;}
            map.floors[y*map.width + x] = floor_vec[rand_floor] + (rand() % 2);
            // map.ceilings[y*map.width + x] = ceil_vec[rand_ceil] + (rand() % 2);
            map.ceilings[y*map.width + x] = 0;
        }
    }
    
    

    save_maze(maze);
}


// Print the generated maze to the terminal
void print_maze(int maze[MAZE_HEIGHT][MAZE_WIDTH])
{
    printf("\nGenerated maze:\n\n");

    for (int r = 0; r < MAZE_HEIGHT; r++)
    {
        for (int c = 0; c < MAZE_WIDTH; c++)
        {
            printf("%d", maze[r][c]);
        }

        printf("\n");
    }
}


// Save the generated maze to a file
void save_maze(int maze[MAZE_HEIGHT][MAZE_WIDTH])
{
    char fileName[32];
    snprintf(fileName, sizeof(fileName), "levels/level_%d_map.dat", currentLevel);

    FILE* file = fopen(fileName, "w");

    if (file == NULL)
    {
        printf("ERROR: Could not save maze!\n");
        return;
    }

    // Write every matrix value to the file
    for (int r = 0; r < MAZE_HEIGHT; r++)
    {
        for (int c = 0; c < MAZE_WIDTH; c++)
        {
            fprintf(file, "%d,", maze[r][c]);
        }
    }

    fclose(file);

    printf("\nMaze saved successfully to: %s\n", fileName);
}
//load maze to mapW[]
void load_maze(){
    char fileName[32];
    snprintf(fileName, sizeof(fileName), "levels/level_%d_map.dat", currentLevel);

    FILE* file = fopen(fileName, "r");

    if (file == NULL)
    {
        printf("ERROR: Could not load maze!\n");
        return;
    }

    // Write every matrix value to the file
    for (int r = 0; r < map.height; r++){
        for (int c = 0; c < map.width; c++){
             fscanf(file, "%d,", &map.walls[r * map.width + c]);
        }
    }

    fclose(file);

    printf("\nMaze loaded successfully to: %s\n", fileName);
}


