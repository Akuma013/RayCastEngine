#include <GL/gl.h>
#include <GL/freeglut.h>

#include <stdlib.h>

#include "textures.h"
#include "../game/player.h"

#include "../../assets/textures/new_textures.ppm"    
// #include "../../assets/textures/sky.ppm"
#include "../../assets/textures/sky240.ppm"
#include "../../assets/textures/title.ppm"
#include "../../assets/textures/won.ppm"
#include "../../assets/textures/lost.ppm"
#include "../../assets/textures/sprites.txt"
#include "../../assets/textures/All_Buttons.ppm"
#include "../../assets/textures/Goofillet.ppm"
#include "../../assets/textures/weapon.ppm"
#include "../../assets/textures/players.ppm"
#include "../../assets/textures/hp_animated.ppm"
#include "../../assets/textures/hp_sp_empty_frame.ppm"
#include "../../assets/textures/sp_bar.ppm"




// GLsizei number_of_textures = 21;
// GLuint wallTextureID[21];
int txt_map = 0;

unsigned char weapon[];
unsigned char All_Textures[];
unsigned char goofillet[];
unsigned char hp_bar[];
unsigned char sp_bar[];
unsigned char hp_sp_frame[];
int sky[];
int title[];
int won[];
int lost[];
unsigned char sprites[];
unsigned char players[];
int All_Buttons[];


/* players.ppm was exported with soft edges: around every skin there is a
 * ring of pixels that are magenta mixed with the picture instead of the
 * exact 255,0,255 key. The renderer only skips the exact key, so that ring
 * would show up as a pink outline around the other player. This snaps it
 * to the key, once, at startup:
 *   pass 0     pixels that are nearly the key itself
 *   pass 1, 2  pixels on the outline that still lean towards magenta
 *              (more red and more blue than green; skin, fur and hair
 *              never do, they have the least blue)
 * If the sheet is exported again with hard edges this finds nothing and
 * can be removed. */
static int is_key(const unsigned char *px){
    return px[0] == 255 && px[1] == 0 && px[2] == 255;
}

void clean_player_skins(void){
    static unsigned char fringe[PLAYER_TEX_W * PLAYER_TEX_H];
    const int w = PLAYER_TEX_W, h = PLAYER_TEX_H;

    for (int skin = 0; skin < PLAYER_SKINS; skin++)
    {
        unsigned char *cell = &players[skin * w * h * 3];

        for (int pass = 0; pass < 3; pass++)
        {
            //find them first, so one pass does not eat its way into the picture
            for (int y = 0; y < h; y++)
            {
                for (int x = 0; x < w; x++)
                {
                    const unsigned char *px = cell + (y * w + x) * 3;
                    int r = px[0], g = px[1], b = px[2];

                    fringe[y * w + x] = 0;
                    if(is_key(px)){continue;}

                    if(pass == 0){
                        fringe[y * w + x] = (r > 90 && abs(r - b) < 40 && g * 2 < r && g * 2 < b);
                    }
                    else if(r - g > 24 && b - g > 24){
                        //on the outline = at the edge of the cell or next to a transparent pixel
                        fringe[y * w + x] = x == 0 || y == 0 || x == w - 1 || y == h - 1 ||
                                            is_key(px - 3) || is_key(px + 3) || is_key(px - w * 3) || is_key(px + w * 3);
                    }
                }
            }
            for (int i = 0; i < w * h; i++)
            {
                if(fringe[i]){cell[i * 3 + 0] = 255; cell[i * 3 + 1] = 0; cell[i * 3 + 2] = 255;}
            }
        }
    }
}
