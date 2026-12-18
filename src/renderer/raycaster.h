#ifndef RAYCASTER_H
#define RAYCASTER_H

#include "renderer.h"
#define NUM_RAYS   (RENDER_WIDTH )          // pick your quality divisor
#define COLUMN_W   (RENDER_WIDTH / NUM_RAYS)   // pixels each ray covers

#define HALF_H (RENDER_HEIGHT / 2)

#define SHADE_FALLOFF 1080.0f //256.0f def  // distance where shade would hit 0
#define SHADE_MIN     0.15f //0.1f def

extern int depth[NUM_RAYS];
extern float rx, ry;
extern float ra;
extern int rayX[NUM_RAYS];
extern int rayY[NUM_RAYS];
extern int lineOff;
extern int lineH;

extern float rowDist[RENDER_HEIGHT];             // perpendicular floor distance (texture units)
extern float rowWorld[RENDER_HEIGHT];

extern int horizon;
extern float camZ;

typedef struct {
    float dist;   // corrected (fisheye-fixed) distance to the hit
    int tex;      // which texture id was hit (hmt)
    float wallX;  // rx or ry, whichever is used for texture x-coord
    float side;     // 0 = vertical wall hit, 1 = horizontal wall hit (drives shade)
} RayHit;

float distance(float ax, float ay, float bx, float by, float ang);
void drawRays2D();
RayHit castRay(float ra);

static inline int shadeAt(float worldDist){
    float s = 1.0f - worldDist / SHADE_FALLOFF;
    if(s < 0) {s = 0.0f;}
    s *= s;
    if (s < SHADE_MIN) s = SHADE_MIN;
    
    return (int)(s * 256.0f);
}

#endif