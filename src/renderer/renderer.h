#ifndef RENDERER_H
#define RENDERER_H
#include <GL/freeglut.h>

#include "../game/player.h"

#define RENDER_WIDTH 960
#define RENDER_HEIGHT 540
void drawMap2D();
void drawMapRays2D(int v);
void drawPlayer2D();
void drawBullets2D();
void draw_sky(const Player *p);
void draw_damage_flash(Player *p);
void screen(int v);
void init();
void display();
void resize(int w, int h);
void applyVsync(int on);

void frame_animate(float delta_time);

void render();
void setPixel(int x, int y, int r, int g, int b);

extern int map_scale;
extern unsigned char frameBuffer[1920*1080*3];

/* ---- views ---------------------------------------------------------------
 * Every player gets a view: a band of frameBuffer, viewW pixels wide and
 * full height. One player = one view = the whole frame. Two players = two
 * half width views side by side, player 1 on the left. Everything that
 * draws the 3d world writes through viewBuffer and clips to viewW, so it
 * never needs to know which view it is in.
 *
 * A split view still sees SPLIT_FOV degrees, in half the columns. To keep
 * the walls from looking squashed the whole picture is drawn smaller by
 * VIEW_ZOOM, and the rows that frees above and below fill up with sky and
 * floor. A smaller SPLIT_FOV shows less to the sides but everything bigger
 * (30 = same size as single player).
 */
#define FOV        60.0f            // a full screen view, in degrees
#define SPLIT_FOV  60.0f            // each half of a split screen

extern unsigned char *viewBuffer;   // top left pixel of the view being drawn
extern int viewW;                   // its width in pixels
extern float viewFov;               // how many degrees it sees

//all three are what they always were on a full screen view: 1, RENDER_HEIGHT, 0.9 * RENDER_WIDTH
#define VIEW_ZOOM  ((viewW / viewFov) / (RENDER_WIDTH / FOV))    // size of things on screen
#define VIEW_SCALE (RENDER_HEIGHT * VIEW_ZOOM)                   // vertical scale of the projection
#define VIEW_FOCAL (0.9f * RENDER_WIDTH * VIEW_ZOOM)             // focal length for sprites and bullets
extern GLuint screenTex;
extern int vsyncEnabled;

#endif
