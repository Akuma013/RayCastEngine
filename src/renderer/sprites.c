#include <math.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>

#include <GL/gl.h>
#include <GL/freeglut.h>

#include <math.h>

#include "sprites.h"

#include "../game/game.h"
#include "../game/player.h"
#include "../level/map.h"
#include "../level/path.h"
#include "textures.h"
#include "raycaster.h"

#include "../audio/audio.h"

#include "../weapon/weapon.h"
#include "textures.h"


static inline void sort_sprites(int* order,float* sprite_depth, int order_size){
    for (int i = 1; i < order_size; i++){
    int key = order[i];
    int j = i - 1;
    while (j >= 0 && sprite_depth[order[j]] < sprite_depth[key]){
        order[j + 1] = order[j];
        j--;
    }
    order[j + 1] = key;
    }
}


void sprite_update(){
    int x;
    // if picked up dont draw the sprite
    for (x = 0; x < numSprite; x++)
    {
        if(sp[x].type != 1 || sp[x].state != 1){continue;}

        //any player can pick it up
        for (int i = 0; i < numPlayers; i++)
        {
            if (player[i].px < sp[x].x + 30 && player[i].px > sp[x].x - 30 &&
                player[i].py < sp[x].y + 30 && player[i].py > sp[x].y - 30){
                
                printf("PICKUP!\n");
                updatePickupSound(x);

                sp[x].state = 0;
                break;
            }
        }
    }
    
    for (int blt = 0; blt < bullet_count; blt++)
    {
        if(bullet[blt].is_active){
            bullet_update(blt);
        }
    }
    

    //work out the way to every player once, all enemies use it
    path_update();

    for(x = 0; x < numSprite; x++){
        
        if(sp[x].type != 3 || sp[x].state != 1){continue;} //skip if not enemy

        //every enemy goes for whoever it can get to soonest through the maze.
        //walled in with no way to anybody: whoever is closest, like before
        Player *target = path_target(sp[x].x, sp[x].y);
        if(target == NULL){target = nearest_player(sp[x].x, sp[x].y);}

        float ex = target->px - sp[x].x, ey = target->py - sp[x].y;
        float dist2 = ex*ex + ey*ey;

        /* Each enemy carries its own cooldown, so a crowd does not delete
         * the player in a single frame. It ticks down all the time, which
         * means an enemy that has been chasing you is ready to swing the
         * moment it closes in. */
        if (sp[x].atk_timer > 0.0f){ sp[x].atk_timer -= frame_time_ms; }

        // enemy hurts the player
        if (dist2 <= ENEMY_REACH*ENEMY_REACH && sp[x].atk_timer <= 0.0f){

            target->hp -= ENEMY_DAMAGE;
            sp[x].atk_timer = ENEMY_ATTACK_CD;
            target->hurt_flash = HURT_FLASH_MS;
            playerHurtSound();
            printf("player %d hp: %d\n", (int)(target - player) + 1, target->hp);

            //co-op: the team loses as soon as one of them is down
            if(target->hp <= 0){
                target->hp = 0;
                alSourcePlay(diedSource);
                gameState = STATE_LOST;
                return;   //on the lose screen now, stop updating this frame
            }
        }
        //bullet hurts enemy, and kills it once its hp runs out
        for (int blt = 0; blt < bullet_count; blt++)
        {
            if(bullet[blt].is_active){
                check_bullet_collision(blt, x);
            }
        }
        if(sp[x].state == 0){continue;}

        if (dist2 > ENEMY_BODY*ENEMY_BODY){
            //add variation to enemy position and speed
            // float ran  = (float) rand() / (float) (RAND_MAX / 0.1);
            float ran = ENEMY_SPEED * (0.8f + 0.4f * ((float)rand() / RAND_MAX));

            int spx = (int)sp[x].x >> 6, spy = (int)sp[x].y >> 6; //normal grid position
            int spx_add = ((int)sp[x].x + 15) >> 6 , spy_add = ((int)sp[x].y + 15) >> 6; //normal grid pos + offset
            int spx_sub = ((int)sp[x].x - 15) >> 6 , spy_sub = ((int)sp[x].y - 15) >> 6; //normal grid pos - offset

            /* where to walk: around the walls, one cell at a time, until the
             * target is in this cell or the next one, then straight at them.
             * A step never goes past the goal, or the enemy would shake
             * around the middle of every cell it walks through. */
            float goalX, goalY;
            float step = ran*frame_time_ms;
            path_waypoint(target, sp[x].x, sp[x].y, &goalX, &goalY);

            if(sp[x].x > goalX && map.walls[spy*map.width + spx_sub] == 0){sp[x].x -= fminf(step, sp[x].x - goalX);}
            if(sp[x].x < goalX && map.walls[spy*map.width + spx_add] == 0){sp[x].x += fminf(step, goalX - sp[x].x);}
            if(sp[x].y > goalY && map.walls[spy_sub*map.width + spx] == 0){sp[x].y -= fminf(step, sp[x].y - goalY);}
            if(sp[x].y < goalY && map.walls[spy_add*map.width + spx] == 0){sp[x].y += fminf(step, goalY - sp[x].y);} 
        }


        
    }
}


/* Draws one cell of a sprite sheet as a billboard into the current view.
 * The sheet is tex_w wide with its cells stacked top to bottom, `cell`
 * picks one. It is `scale` pixels big on screen and stands on screenY.
 * Magenta is transparent, and walls closer than cam_depth hide it. */
static void draw_billboard(const unsigned char *sheet, int tex_w, int tex_h, int cell,
                           float screenX, float screenY, int scale, float cam_depth, int shade){
    int x, y;
    int t_y;
    float t_x_step, t_y_step;

    if(scale < 1){return;} if(scale > RENDER_WIDTH){scale = RENDER_WIDTH;}  // was render width

    t_x_step = (tex_w - 0.5f) / scale;
    t_y_step = (float)tex_h / scale;


    int yStart = (screenY >= RENDER_HEIGHT) ? (int)screenY - RENDER_HEIGHT + 1 : 0;
    int yEnd = scale; if(yEnd > (int)screenY + 1) {yEnd = (int)screenY + 1;}

    int xs = (int)(screenX - (scale >> 1));
    int xa = xs < 1 ? 1 : xs;
    int xb = (xs + scale > viewW) ? viewW : xs + scale;

    if(yStart >= yEnd || xa >= xb){return;} //nothing of it is on screen

    static int colOff[RENDER_WIDTH];

    for (x = xa; x < xb; x++){
        colOff[x] = (cam_depth < depth[x / COLUMN_W]) 
        ? ((int)((x - xs) * t_x_step) * 3 + cell * tex_w * tex_h * 3) : -1;                 
    }
    
    unsigned char *row = &viewBuffer[((int)screenY - yStart) * RENDER_WIDTH  * 3];

    for (y = yStart; y < yEnd; y++, row -= RENDER_WIDTH *  3){
        
        t_y = (tex_h - 1) - (int)(y * t_y_step);
        if (t_y < 0) t_y = 0;
        const unsigned char *trow = &sheet[t_y * tex_w * 3];

        unsigned char *dst = row + xa * 3;
        for (x = xa; x < xb; x++, dst+= 3)
        {
            int c = colOff[x];
            if (c < 0){continue;}
            const unsigned char *src = trow + c;
            if (src[0] == 255 && src[1] == 0 && src[2] == 255) {continue;}
            dst[0] = (src[0] * shade) >> 8;
            dst[1] = (src[1] * shade) >> 8;
            dst[2] = (src[2] * shade) >> 8;                
        }
        
    }
}


/* Draws everything that stands in the world as player p sees it: the
 * sprites, the enemies and the other players. CS and SN (the rotation of
 * p's camera) are set by render_view() before this is called. */
void drawSprite(const Player *p){

    int s;

    /* the other players go through the same depth sort as the sprites.
     * They live in the slots after the last sprite: MAX_SPRITES + player. */
    static int order[MAX_SPRITES + MAX_PLAYERS];
    static float relative_x[MAX_SPRITES + MAX_PLAYERS];
    static float relative_y[MAX_SPRITES + MAX_PLAYERS];
    static float camera_depth[MAX_SPRITES + MAX_PLAYERS];

    int n = 0;

    for (s = 0; s < numSprite; s++){
        if (sp[s].state != 1) continue;
        relative_x[s] = sp[s].x - p->px;
        relative_y[s] = sp[s].y - p->py;
        camera_depth[s] = relative_x[s] * CS - relative_y[s] * SN;          // same formula as cameraDepth
        if (camera_depth[s] <= 0.01f) continue;
        order[n] = s;
        n++;
    }

    for (int i = 0; i < numPlayers; i++){
        if (&player[i] == p) continue;   //you do not see yourself
        s = MAX_SPRITES + i;
        relative_x[s] = player[i].px - p->px;
        relative_y[s] = player[i].py - p->py;
        camera_depth[s] = relative_x[s] * CS - relative_y[s] * SN;
        if (camera_depth[s] <= 0.01f) continue;
        order[n] = s;
        n++;
    }

    sort_sprites(order, camera_depth, n);





    for (int i = 0; i < n; i++)
    {
        s = order[i];
        float heightZ = (s < MAX_SPRITES) ? sp[s].z : PLAYER_Z; 

        float dist = sqrtf(relative_x[s] * relative_x[s] + relative_y[s] * relative_y[s]);
        int shade = shadeAt(dist);
        
        float cameraX = relative_y[s] * CS + relative_x[s] * SN;

        const float focalLength = VIEW_FOCAL;  //was 1728.0f //previous magic number 108.0

        float screenX = (cameraX * focalLength /camera_depth[s]) + (viewW >> 1); //convert to screen x, y  
        float screenY = ((heightZ + p->camZ) * focalLength /camera_depth[s]) + (horizon);  // heightZ - camZ !!!!!!!

        
        
        if(s >= MAX_SPRITES){
            //another player, wearing the skin they picked in the menu
            draw_billboard(players, PLAYER_TEX_W, PLAYER_TEX_H, player[s - MAX_SPRITES].skin,
                           screenX, screenY, PLAYER_SIZE*VIEW_SCALE/camera_depth[s], camera_depth[s], shade);
        }
        else if(sp[s].type != 3){
            draw_billboard(sprites, SPRITE_WIDTH, SPRITE_HEIGHT, sp[s].map,
                           screenX, screenY, SPRITE_HEIGHT*VIEW_SCALE/camera_depth[s], camera_depth[s], shade);
        }
        else{
            draw_billboard(goofillet, ENEMY_WIDTH, ENEMY_HEIGHT, txt_map,
                           screenX, screenY, ENEMY_HEIGHT*VIEW_SCALE/camera_depth[s], camera_depth[s], shade); //80
        }
    }
    
    
}




// void drawSprite(){

//     int x,y, s;
//     int scale;
//     float t_x, t_y;
//     float t_x_step, t_y_step;
//     int pixel;
//     int red, green, blue;
    
//     float CS = cos(degToRad(player.pa)), SN = sin(degToRad(player.pa)); //rotate around origin

//     if(frame_timer <= 0){
//             txt_map++;
//             txt_map %= 4;
//             frame_timer = 100.0f;
//     }
//     for (s = 0; s < numSprite; s++)
//     {
//         if(sp[s].state != 1){continue;}

//         float relativeX = sp[s].x - player.px; // temp float vars
//         float relativeY = sp[s].y - player.py;
//         float heightZ = sp[s].z; 

//         float dist = sqrtf(relativeX * relativeX + relativeY * relativeY);
//         int shade = shadeAt(dist);
        
//         float cameraX = relativeY * CS + relativeX * SN;
//         float cameraDepth = relativeX * CS - relativeY * SN;

        
//         if (cameraDepth <= 0.01f) continue;

//         const float focalLength = 0.9f * RENDER_WIDTH;  //was 1728.0f

//         float screenX = (cameraX * focalLength /cameraDepth) + (RENDER_WIDTH/2); //convert to screen x, y   prev  120,80
//         float screenY = (heightZ * focalLength /cameraDepth) + (RENDER_HEIGHT/2); //previous magic number 108.0

        
        
//         if(sp[s].type != 3){
//             scale = SPRITE_HEIGHT*RENDER_HEIGHT/cameraDepth; //80
//             if(scale < 1){continue;} if(scale > RENDER_WIDTH){scale = RENDER_WIDTH;}  // was render width

//             t_x = 0, t_y = SPRITE_HEIGHT - 1;
//             t_x_step = (float)(SPRITE_WIDTH - 0.5f) / (float) scale;
//             t_y_step = (float)SPRITE_HEIGHT / (float)scale;


//             int yStart = (screenY >= RENDER_HEIGHT) ? (int)screenY - RENDER_HEIGHT + 1 : 0;
//             int yEnd = scale; if(yEnd > (int)screenY + 1) {yEnd = (int)screenY + 1;}

//             static int rowOff[RENDER_WIDTH + 1];

//             for (y = yStart; y < yEnd; y++)
//             {
//                 t_y = (SPRITE_HEIGHT - 1) - (int)(y * t_y_step);
//                 if (t_y < 0) t_y = 0;
//                 rowOff[y] = t_y * SPRITE_WIDTH * 3;
//             }
            
            
//             for ( x = screenX - scale/2; x < screenX + scale/2 ; x++){
//                 if (x <= 0 || x >= RENDER_WIDTH || cameraDepth <= 0 || cameraDepth >= depth[x /COLUMN_W]){
//                     t_x += t_x_step;   // keep the texture column aligned
//                     continue;
//                 }
//                 int col = (int)t_x * 3 + sp[s].map * SPRITE_HEIGHT * SPRITE_WIDTH * 3;
//                 unsigned char *dst = &frameBuffer[(((int)screenY - yStart) * RENDER_WIDTH + x) * 3];

//                 for (y = yStart; y < yEnd; y++, dst -= RENDER_WIDTH *  3)
//                 {
//                     // pixel = ((int)t_y*SPRITE_WIDTH + (int) t_x ) * 3 + (sp[s].map * SPRITE_HEIGHT*SPRITE_WIDTH*3);
//                     unsigned char *src = &sprites[rowOff[y] + col];
//                     if (src[0] == 255 && src[1] == 0 && src[2] == 255) {continue;}
//                     dst[0] = (src[0] * shade) >> 8;
//                     dst[1] = (src[1] * shade) >> 8;
//                     dst[2] = (src[2] * shade) >> 8;                
//                 }
//                 t_x += t_x_step;
                
//             }
//         }
//         else{

//             scale = ENEMY_HEIGHT*RENDER_HEIGHT/cameraDepth; //80
//             if(scale < 1){continue;} if(scale > RENDER_WIDTH){scale = RENDER_WIDTH;}  // was render width

//             t_x = 0, t_y = ENEMY_HEIGHT - 1;
//             t_x_step = (float)(ENEMY_WIDTH - 0.5f) / (float) scale;
//             t_y_step = (float)ENEMY_HEIGHT / (float)scale;
            
//             int yStart = (screenY >= RENDER_HEIGHT) ? (int)screenY - RENDER_HEIGHT + 1 : 0;
//             int yEnd = scale; if(yEnd > (int)screenY + 1) {yEnd = (int)screenY + 1;}

//             static int rowOff[RENDER_WIDTH + 1];

            

//              for (y = yStart; y < yEnd; y++)
//             {
//                 t_y = (ENEMY_HEIGHT - 1) - (int)(y * t_y_step);
//                 if (t_y < 0) t_y = 0;
//                 rowOff[y] = t_y * ENEMY_WIDTH * 3;
//             }
//             for ( x = screenX - scale/2; x < screenX + scale/2 ; x++){

//                  if (x <= 0 || x >= RENDER_WIDTH || cameraDepth <= 0 || cameraDepth >= depth[x /COLUMN_W]){
//                     t_x += t_x_step;   // keep the texture column aligned
//                     continue;
//                 }

//                 int col = (int)t_x * 3 + txt_map * ENEMY_HEIGHT * ENEMY_WIDTH * 3;
//                 unsigned char *dst = &frameBuffer[(((int)screenY - yStart) * RENDER_WIDTH + x) * 3];
                
//                 for (y = yStart; y < yEnd; y++, dst -= RENDER_WIDTH * 3)
//                 {
//                     unsigned char *src = &goofillet[rowOff[y] + col];
//                     if (src[0] == 255 && src[1] == 0 && src[2] == 255) {continue;}
//                     dst[0] = (src[0] * shade) >> 8;
//                     dst[1] = (src[1] * shade) >> 8;
//                     dst[2] = (src[2] * shade) >> 8;                  
//                 }
//                 t_x += t_x_step;
                
//             }
//         }
//     }
    
    
// }







