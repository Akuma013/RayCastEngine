#include <GL/freeglut.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "renderer.h"

#ifdef _WIN32
    #include <windows.h>
    typedef BOOL (APIENTRY *PFNWGLSWAPINTERVALEXTPROC)(int);
#else
    #include <GL/glx.h>
    //typedef int (*PFNGLXSWAPINTERVALEXTPROC)(Display*, GLXDrawable, int);
#endif

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

#include "../game/game.h"
#include "../game/player.h"
#include "../level/map.h"

#include "../audio/audio.h"
#include "../editor/editor.h"
#include "sprites.h"
#include "raycaster.h"
#include "hud.h"

#include "textures.h"
#include "../weapon/weapon.h"

#include "../input/input.h"

//VSYNC
int vsyncEnabled = 1;

static void print_fps(){
    static float fpsTimer = 0;
    static int frameCount = 0;
    fpsTimer += frame_time_ms;
    frameCount++;
    if (fpsTimer >= 500.0f){
        printf("FPS: %.1f\n", 1000.0f * frameCount / fpsTimer);
        fpsTimer = 0;
        frameCount = 0;
    }
}

void applyVsync(int on){
#ifdef _WIN32
    PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT =
        (PFNWGLSWAPINTERVALEXTPROC) wglGetProcAddress("wglSwapIntervalEXT");
    if (wglSwapIntervalEXT) wglSwapIntervalEXT(on);
#else
    PFNGLXSWAPINTERVALEXTPROC glXSwapIntervalEXT =
        (PFNGLXSWAPINTERVALEXTPROC) glXGetProcAddress((const GLubyte*)"glXSwapIntervalEXT");
    if (glXSwapIntervalEXT){
        Display *dpy = glXGetCurrentDisplay();
        GLXDrawable drawable = glXGetCurrentDrawable();
        glXSwapIntervalEXT(dpy, drawable, on);
    }
#endif
}


unsigned char frameBuffer[1920*1080*3];
unsigned char *viewBuffer = frameBuffer;
int viewW = RENDER_WIDTH;
float viewFov = FOV;
GLuint screenTex;
int map_scale = 8;


void frame_animate(float delta_time){ // new (to change)
    if(frame_timer <= 0){
        //enemy animation
        txt_map++;
        txt_map %= 4;
        frame_timer = 100.0f;
    }
}


//x, y are inside the view that is being drawn
void setPixel(int x, int y, int r, int g, int b){
    if (x < 0 || x >= viewW || y < 0 || y >= RENDER_HEIGHT) return;
    int index = (y * RENDER_WIDTH + x) * 3;
    viewBuffer[index + 0] = r;
    viewBuffer[index + 1] = g;
    viewBuffer[index + 2] = b;
    
    
}

//v = which player's rays
void drawMapRays2D(int v){
        // Draw Rays
        glLineWidth(2);
        glBegin(GL_LINES);
        glColor3f(0,1, 0);
        for (int i = 0; i < RENDER_WIDTH / numPlayers; i++)
        {
            glVertex2i(player[v].px /map_scale, player[v].py /map_scale);
            glVertex2i(rayX[v][i]/map_scale, rayY[v][i]/map_scale);
        }
        
        glEnd();//draw 2d rays
}
void drawMap2D(){
    int x, y, xo, yo;
    
    for (y = 0; y < map.height; y++){
        for (x = 0; x < map.width; x++){
            if(map.walls[y*map.width + x] > 0)
                glColor3f(1,1,1);
            else
                glColor3f(0,0,0);
            
            xo = mapS / map_scale * x, yo = mapS / map_scale * y;
            glBegin(GL_QUADS);
            glVertex2i(xo        + 1, yo        + 1);
            glVertex2i(xo        + 1, yo + mapS / map_scale - 1);
            glVertex2i(xo + mapS / map_scale - 1, yo + mapS / map_scale - 1);
            glVertex2i(xo + mapS / map_scale - 1, yo        + 1);
            glEnd();
            
        }
        
    }


    
}

 
void drawPlayer2D(){
    glPointSize(8);
    glBegin(GL_POINTS); 
    for (int i = 0; i < numPlayers; i++)
    {
        //player 1 yellow, player 2 cyan
        if(i == 0){glColor3f(1,1,0);} else {glColor3f(0,1,1);}
        glVertex2i(player[i].px / map_scale,player[i].py / map_scale);
    }
    glEnd();

    // glLineWidth(3);
    // glBegin(GL_LINES);
    // glVertex2i(px, py);
    // glVertex2i(px + pdx*20, py + pdy*20);
    // glEnd();
}


void drawBullets2D(){
    for (int blt = 0; blt < bullet_count; blt++)
    {
        if(bullet[blt].is_active){
             glColor3f(0.5,0,0.5);
            glPointSize(8);
            glBegin(GL_POINTS); 
            glVertex2i(bullet[blt].bx / map_scale,bullet[blt].by / map_scale);
            glEnd();
        }
    }
    
}

/* Tints the finished view towards red for HURT_FLASH_MS after a hit.
 * Red is pushed up and green/blue pulled down, so it reads as a flash
 * rather than just a brighter picture. Runs last, over the weapon too,
 * and costs nothing on frames where hurt_flash is 0. Only the view of
 * the player who was hit flashes.
 * The decay lives here because render() calls this exactly once a frame
 * for every player. */
void draw_damage_flash(Player *p){
    if(p->hurt_flash <= 0.0f){ return; }

    float t = p->hurt_flash / HURT_FLASH_MS;
    if(t > 1.0f){ t = 1.0f; }

    int a = (int)(t * HURT_FLASH_MAX);
    if(a > 0){
        //row by row: the view is only part of every frameBuffer row
        for(int y = 0; y < RENDER_HEIGHT; y++){
            unsigned char *px = viewBuffer + (size_t)y * RENDER_WIDTH * 3;
            unsigned char *end = px + viewW * 3;

            for(; px < end; px += 3){
                px[0] = (unsigned char)(px[0] + (((255 - px[0]) * a) >> 8));
                px[1] = (unsigned char)(px[1] - ((px[1] * a) >> 8));
                px[2] = (unsigned char)(px[2] - ((px[2] * a) >> 8));
            }
        }
    }

    p->hurt_flash -= frame_time_ms;
    if(p->hurt_flash < 0.0f){ p->hurt_flash = 0.0f; }
}

//DRAW SKY
void draw_sky(const Player *p){
    int x, y;
    //size of one sky pixel on screen. The sky is drawn as small as the rest
    //of the view, so on a split view it repeats to fill the height
    float qw = (float)RENDER_WIDTH / 240.0f * VIEW_ZOOM;
    float qh = (float)RENDER_HEIGHT / 135.0f * VIEW_ZOOM;
    glBegin(GL_QUADS); 
    for (y = 0; y * qh < RENDER_HEIGHT; y++) // 40
    {
        int yo = ((( (int) p->pitch >> 2) - y) % 135 + 135) % 135; //120

        float skyOffs = p->pa * (480.0f / 360.0f);
        for (x = 0; x * qw < viewW; x++) //120
        {
            int xo = (((int)(skyOffs - x) % 240) + 240) % 240;
            

            int pixel = (yo*240 +  xo ) * 3; //120
            int red = sky[pixel + 0];
            int green = sky[pixel + 1];
            int blue = sky[pixel + 2];
            
            
            for (int py_ = (int)(y * qh); py_ < (int)(y * qh + qh); py_++)
            {
                for (int px_ = (int)(x * qw); px_ < (int)(x * qw + qw); px_++)
                {
                    setPixel(px_, py_, red, green, blue);
                }
            }
        }   
    }
    glEnd();
    
}




//DRAW SCREEN
void screen(int v){
    int x, y;
    int *T;
    int w = 120, h = 80;        //won and lost pictures are 120x80
    if (v == 1){T = title; w = 480; h = 270;}  //the title picture is 480x270
    if (v == 2){T = won;}
    if (v == 3){T = lost;}

    //glPointSize(8);
    float qw = 1920.0 / w;  // quad width:  4 for the title, 16 for won/lost
    float qh = 1080.0 / h;  // quad height: 4 for the title, 13.5 for won/lost
    glBegin(GL_QUADS);
    for (y = 0; y < h; y++)
    {
        for (x = 0; x < w; x++)
        {
            int pixel = (y*w + x) * 3;
            int red = T[pixel + 0] * fade;
            int green = T[pixel + 1] * fade;
            int blue = T[pixel + 2] * fade;
            
            
            glColor3ub(red, green, blue);
            glVertex2i(x*qw ,y * qh ); 
            glVertex2i(x*qw + qw,y * qh ); 
            glVertex2i(x*qw + qw,y * qh + qh); 
            glVertex2i(x*qw ,y * qh + qh ); 
            
        }   
    }
    glEnd();
    if (fade < 1){fade += 0.001*frame_time_ms;}
    if (fade > 1){fade = 1;}
    
    
    
}


//INIT
void init(){
    glClearColor(0.3,0.3,0.3,0);
    glPointSize(8); //AAAAAAA

    if(!map_init(&map, 35, 13)){
        fprintf(stderr, "Failed to allocate map\n");
        return;
    }

    restore();

    glGenTextures(1, &screenTex); //create
    glBindTexture(GL_TEXTURE_2D, screenTex); // choose as current one
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, RENDER_WIDTH, RENDER_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL); //allocate

    // draw style GL_NEAREST for retro look / GL_LINEAR for smoother view ( can make texture blurry )
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    // tell GL not to repeat/wrap it at the edges, just clamp
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    

    // add textures to gpu
    // glEnable(GL_TEXTURE_2D);
    // glGenTextures(number_of_textures, wallTextureID);
    // for (int i = 0; i < 21; i++)
    // {
    //     glBindTexture(GL_TEXTURE_2D, wallTextureID[i]);
    //     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 32, 32, 0, GL_RGB, GL_UNSIGNED_BYTE, &All_Textures[i * 32 * 32 * 3]);
    //     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    //     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    //     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    //     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // }
    
    // glDisable(GL_TEXTURE_2D);


    glutSetCursor(GLUT_CURSOR_NONE);
    
    clean_player_skins();


    // sp[1].type = 2; sp[1].state = 1; sp[1].map = 1; sp[1].x = 1.5 * 64; sp[1].y = 4.5 * 64; sp[1].z =  0; // light 1
    // sp[2].type = 2; sp[2].state = 1; sp[2].map = 1; sp[2].x = 3.5 * 64; sp[2].y = 4.5 * 64; sp[2].z =  0; // light 2
    // sp[0].type = 1; sp[0].state = 1; sp[0].map = 0; sp[0].x = 1.5 * 64; sp[0].y = 5 * 64; sp[0].z = 20; // key 
    // sp[1].type = 3; sp[1].state = 1; sp[1].map = 2; sp[1].x = 2.5 * 64; sp[1].y = 2 * 64; sp[1].z = 20; // enemy
    // add color for 2D edit view
    // sp[0].r = 255; sp[0].g = 0; sp[0].b = 0;
    // sp[1].r = 255; sp[1].g = 255; sp[1].b = 0;

    

    applyVsync(vsyncEnabled);

    for (int i = 0; i < MAX_PLAYERS; i++){player_rotate(&player[i], 0);}
    
}




//DISPLAY


void display(){
    //fps
    frame2 = glutGet(GLUT_ELAPSED_TIME); frame_time_ms = (frame2 - frame1); frame1 = glutGet(GLUT_ELAPSED_TIME);
    print_fps();
    
    //game update
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    game_update();
    
    //frame upd
    frame_animate(frame_time_ms);
    update_gamepad();
    player_bob(frame_time_ms);
    
    //music and sfx
    updateMusic();
    updateListener();
    updateFootsteps(frame_time_ms / 1000.0f);
    for(int x = 0; x < numSprite; x++){
        if(sp[x].type != 3){continue;} //skip if not enemy
        updateEnemySound(x);
    }
    

    update_timer(frame_time_ms);

    glutPostRedisplay();
    glutSwapBuffers();
    
}

void resize(int w, int h){
    // glutReshapeWindow(1920, 1080); //960, 640
    int actualW = glutGet(GLUT_WINDOW_WIDTH);
    int actualH = glutGet(GLUT_WINDOW_HEIGHT);
    glViewport(0, 0, actualW, actualH);
}


//draws the world as player v sees it, into that player's band of frameBuffer
static void render_view(int v){
    Player *p = &player[v];

    viewW = RENDER_WIDTH / numPlayers;
    viewFov = (numPlayers == 1) ? FOV : SPLIT_FOV;
    viewBuffer = frameBuffer + (size_t)v * viewW * 3;

    //camera rotation, shared by draw_bullet() and drawSprite()
    CS = cos(degToRad(p->pa)), SN = sin(degToRad(p->pa));

    //memset(frameBuffer, 128, sizeof(frameBuffer));
    draw_sky(p); 
    // draw_floor2D();
    drawRays2D(p);
    draw_bullet(p);
    drawSprite(p);
    draw_weapon(p);   // HUD gun, always last so nothing paints over it
    draw_damage_flash(p);   // red tint sits over everything, gun included
    draw_hud(p);            // health and stamina, over the tint so they keep their colours
}

void render(){
    int v;
    for (v = 0; v < numPlayers; v++){render_view(v);}
    
    glBindTexture(GL_TEXTURE_2D, screenTex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, RENDER_WIDTH, RENDER_HEIGHT, GL_RGB, GL_UNSIGNED_BYTE, frameBuffer);
    // Uploads your whole finished frameBuffer into the already-allocated GPU texture.
    // This is the one bulk transfer per frame — cheap compared to thousands of glVertex2i calls.

    
    glColor3ub(255, 255, 255);
    glEnable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    glTexCoord2f(0,0); glVertex2i(0,0);
    glTexCoord2f(1,0); glVertex2i(1920, 0);
    glTexCoord2f(1,1); glVertex2i(1920, 1080);
    glTexCoord2f(0,1); glVertex2i(0, 1080);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    //one 2d map in the corner of every view, with that player's rays on it
    for (v = 0; v < numPlayers; v++)
    {
        glPushMatrix();
        glTranslatef(v * (1920 / numPlayers), 0, 0);
        drawMap2D();
        drawMapRays2D(v);
        drawPlayer2D();
        drawBullets2D();
        glPopMatrix();
    }

    //line between the two views
    if(numPlayers > 1){
        glColor3ub(0, 0, 0);
        glBegin(GL_QUADS);
        glVertex2i(960 - 2, 0);
        glVertex2i(960 + 2, 0);
        glVertex2i(960 + 2, 1080);
        glVertex2i(960 - 2, 1080);
        glEnd();
    }
    
}
