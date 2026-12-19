#ifndef TEXTURES_H
#define TEXTURES_H

#include <GL/gl.h>   // GLsizei, GLuint

#define TEX      256
#define TEX_MASK 255
#define TEX_SHIFT 8

extern unsigned char weapon[];
extern int txt_map;
extern unsigned char All_Textures[];
extern unsigned char goofillet[];
extern int sky[];
extern int title[];
extern int won[];
extern int lost[];
extern unsigned char sprites[];
extern unsigned char players[];
extern unsigned char hp_bar[];
extern unsigned char sp_bar[];
extern unsigned char hp_sp_frame[];
extern int All_Buttons[];
extern GLsizei number_of_textures;
extern GLuint wallTextureID[21];

void clean_player_skins(void);

#endif
