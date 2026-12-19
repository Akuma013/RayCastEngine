#include <stdio.h>
#include <GL/gl.h>
#include <GL/freeglut.h>

#include "menu.h"

#include "../game/game.h"
#include "../game/player.h"
#include "../input/input.h"
#include "../renderer/renderer.h"
#include "../renderer/textures.h"

/* ---- layout --------------------------------------------------------------
 * Everything is placed in the same 1920x1080 space the rest of the game
 * draws in. A button is a rectangle with a label. get_button() is the one
 * place that knows where the buttons are and which screen they belong to,
 * it is used both to draw them and to find out which one was clicked.
 */
enum { PAGE_START, PAGE_SETUP };

enum {
    BTN_ONE, BTN_TWO,                               //start: 1 player, 2 players
    BTN_P1_PREV, BTN_P1_NEXT, BTN_P1_CONTROLS,      //setup: player 1 skin and controls
    BTN_P2_PREV, BTN_P2_NEXT, BTN_P2_CONTROLS,      //setup: player 2 skin and controls
    BTN_BACK, BTN_PLAY,                             //setup
    BTN_COUNT
};

typedef struct
{
    int x, y, w, h;
    const char *label;
}Button;

#define SKIN_ZOOM 4                             // screen pixels per skin pixel
#define SKIN_SIZE (PLAYER_TEX_W * SKIN_ZOOM)    // size of the skin preview
#define SKIN_Y    330                           // top of the skin preview

static int page = PAGE_START;
static int mouseX = -1, mouseY = -1; // where the mouse is, in 1920x1080 space

/* what was picked on the setup screen
 * soloControls, 1 player:  0 = keyboard + mouse and gamepad together, like the game always had
 *                          1 = keyboard + mouse only
 *                          2 = gamepad only
 * padFirst, 2 players:     0 = keyboard is player 1 and gamepad player 2, 1 = the other way round */
static int soloControls = 0;
static int padFirst = 0;


//tell the input code who each device drives
static void apply_controls(){
    if(numPlayers == 1){
        keyboardPlayer = (soloControls == 2) ? NO_PLAYER : 0;
        gamepadPlayer = (soloControls == 1) ? NO_PLAYER : 0;
    }else{
        keyboardPlayer = padFirst ? 1 : 0;
        gamepadPlayer = padFirst ? 0 : 1;
    }
}

static const char *controls_label(int i){
    if(i == keyboardPlayer && i == gamepadPlayer){return "KEYBOARD + GAMEPAD";}
    if(i == keyboardPlayer){return "KEYBOARD + MOUSE";}
    return "GAMEPAD";
}

//middle of player i's column
static int column_x(int i){
    if(numPlayers == 1){return 960;}
    return 520 + i * 880;
}

//fills b and returns 1 if the button is on screen right now
static int get_button(int id, Button *b){
    int i = (id >= BTN_P2_PREV && id <= BTN_P2_CONTROLS);   //which player's column

    if(page == PAGE_START){
        switch (id)
        {
        case BTN_ONE: *b = (Button){540, 690, 380, 100, "1 PLAYER"}; return 1;
        case BTN_TWO: *b = (Button){1000, 690, 380, 100, "2 PLAYERS"}; return 1;
        }
        return 0;
    }

    switch (id)
    {
    case BTN_P1_PREV:
    case BTN_P2_PREV:
        if(i >= numPlayers){return 0;}
        *b = (Button){column_x(i) - SKIN_SIZE/2 - 110, SKIN_Y + 78, 80, 100, "<"};
        return 1;

    case BTN_P1_NEXT:
    case BTN_P2_NEXT:
        if(i >= numPlayers){return 0;}
        *b = (Button){column_x(i) + SKIN_SIZE/2 + 30, SKIN_Y + 78, 80, 100, ">"};
        return 1;

    case BTN_P1_CONTROLS:
    case BTN_P2_CONTROLS:
        if(i >= numPlayers){return 0;}
        *b = (Button){column_x(i) - 220, SKIN_Y + SKIN_SIZE + 84, 440, 70, controls_label(i)};
        return 1;

    case BTN_BACK: *b = (Button){500, 880, 280, 100, "BACK"}; return 1;
    case BTN_PLAY: *b = (Button){820, 880, 600, 100, "PLAY"}; return 1;
    }
    return 0;
}

static int inside(const Button *b, int x, int y){
    return x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h;
}


/* ---- what the buttons do ---------------------------------------------- */

void menu_open(){
    if(gameState != STATE_MENU){fade = 0;}  //the title picture fades in again
    gameState = STATE_MENU;
    page = PAGE_START;
}

//start screen: 1 PLAYER or 2 PLAYERS was picked, go on to the setup screen
static void menu_players(int n){
    numPlayers = n;
    apply_controls();
    page = PAGE_SETUP;
}

//setup: the controls button under a player
static void menu_controls(){
    if(numPlayers == 1){soloControls = (soloControls + 1) % 3;}
    else {padFirst = !padFirst;}    //two devices, two players: they trade
    apply_controls();
}

void menu_skin(int who, int dir){
    if(page != PAGE_SETUP){return;}
    if(who == NO_PLAYER){who = 0;}  //a device nobody plays on still works in the menu
    if(who >= numPlayers){return;}
    player[who].skin = (player[who].skin + dir + PLAYER_SKINS) % PLAYER_SKINS;
}

void menu_play(){
    if(page != PAGE_SETUP){return;}
    currentLevel = 1;
    gameState = STATE_LOAD;
}

void menu_key(unsigned char key){
    if(page == PAGE_START){
        if(key == '1'){menu_players(1);}
        if(key == '2'){menu_players(2);}
    }else{
        if(key == 13){menu_play();}             //enter
        if(key == 27){page = PAGE_START;}       //esc
    }
}


/* ---- mouse ---------------------------------------------------------------
 * The window is not always 1920x1080, the mouse comes in window pixels.
 */
void menu_hover(int x, int y){
    mouseX = x * 1920 / glutGet(GLUT_WINDOW_WIDTH);
    mouseY = y * 1080 / glutGet(GLUT_WINDOW_HEIGHT);
}

void menu_click(int x, int y){
    Button b;
    menu_hover(x, y);

    for (int id = 0; id < BTN_COUNT; id++)
    {
        if(!get_button(id, &b) || !inside(&b, mouseX, mouseY)){continue;}

        if(id == BTN_ONE){menu_players(1);}
        if(id == BTN_TWO){menu_players(2);}
        if(id == BTN_P1_PREV){menu_skin(0, -1);}
        if(id == BTN_P1_NEXT){menu_skin(0, 1);}
        if(id == BTN_P2_PREV){menu_skin(1, -1);}
        if(id == BTN_P2_NEXT){menu_skin(1, 1);}
        if(id == BTN_P1_CONTROLS || id == BTN_P2_CONTROLS){menu_controls();}
        if(id == BTN_BACK){page = PAGE_START;}
        if(id == BTN_PLAY){menu_play();}
        return;
    }
}


/* ---- drawing ----------------------------------------------------------- */

static void draw_rect(int x, int y, int w, int h, int r, int g, int b){
    glColor3ub(r, g, b);
    glBegin(GL_QUADS);
    glVertex2i(x    , y    );
    glVertex2i(x + w, y    );
    glVertex2i(x + w, y + h);
    glVertex2i(x    , y + h);
    glEnd();
}

/* Text out of GLUT's stroke font, so the menu needs no font texture.
 * cx is the middle of the text, y its baseline, size the height of a
 * capital letter in pixels. */
static void draw_text(const char *text, int cx, int y, float size, int r, int g, int b){
    const unsigned char *c;
    float scale = size / 100.0f;    // a capital is about 100 units tall in this font
    float width = 0;

    for (c = (const unsigned char *)text; *c; c++){width += glutStrokeWidth(GLUT_STROKE_ROMAN, *c);}

    glColor3ub(r, g, b);
    glLineWidth(size > 40 ? 5 : (size > 22 ? 3 : 2));
    glPushMatrix();
    glTranslatef(cx - width * scale / 2, y, 0);
    glScalef(scale, -scale, 1);     // the screen's y runs down, the font's runs up
    for (c = (const unsigned char *)text; *c; c++){glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);}
    glPopMatrix();
}

static void draw_button(int id, const Button *b){
    int hover = inside(b, mouseX, mouseY);
    int red = 58, green = 64, blue = 92;
    float size = 24;

    if(hover){red = 86; green = 96; blue = 138;}

    //the two on the title picture: red like its lettering, with the same black outline
    if(id == BTN_ONE || id == BTN_TWO){
        red = hover ? 255 : 208; green = hover ? 48 : 0; blue = hover ? 48 : 0;
        size = 36;
        draw_rect(b->x - 8, b->y - 8, b->w + 16, b->h + 16, 0, 0, 0);
    }
    if(id == BTN_PLAY){
        red = hover ? 70 : 46; green = hover ? 190 : 150; blue = hover ? 96 : 70;
        size = 44;
    }

    draw_rect(b->x, b->y, b->w, b->h, red, green, blue);
    draw_text(b->label, b->x + b->w/2, b->y + b->h/2 + size/2, size, 255, 255, 255);
}

//one 64x64 skin out of players[], SKIN_ZOOM times bigger, magenta left out
static void draw_skin(int skin, int posX, int posY){
    const unsigned char *src = &players[skin * PLAYER_TEX_W * PLAYER_TEX_H * 3];

    glBegin(GL_QUADS);
    for (int y = 0; y < PLAYER_TEX_H; y++)
    {
        for (int x = 0; x < PLAYER_TEX_W; x++, src += 3)
        {
            if (src[0] == 255 && src[1] == 0 && src[2] == 255) {continue;}

            glColor3ub(src[0], src[1], src[2]);
            glVertex2i(posX + x*SKIN_ZOOM            , posY + y*SKIN_ZOOM            );
            glVertex2i(posX + x*SKIN_ZOOM + SKIN_ZOOM, posY + y*SKIN_ZOOM            );
            glVertex2i(posX + x*SKIN_ZOOM + SKIN_ZOOM, posY + y*SKIN_ZOOM + SKIN_ZOOM);
            glVertex2i(posX + x*SKIN_ZOOM            , posY + y*SKIN_ZOOM + SKIN_ZOOM);
        }
    }
    glEnd();
}

//setup screen: one column per player with their skin, and the controls button under it
static void draw_setup(){
    char line[128];
    const char *pad = gamepad_name();

    draw_rect(0, 0, 1920, 1080, 22, 24, 36);
    draw_text(numPlayers == 1 ? "1 PLAYER" : "2 PLAYERS", 960, 150, 60, 208, 0, 0);

    for (int i = 0; i < numPlayers; i++)
    {
        int cx = column_x(i);

        snprintf(line, sizeof(line), "PLAYER %d", i + 1);
        draw_text(line, cx, SKIN_Y - 30, 30, 255, 255, 255);

        draw_rect(cx - SKIN_SIZE/2 - 6, SKIN_Y - 6, SKIN_SIZE + 12, SKIN_SIZE + 12, 120, 130, 170);
        draw_rect(cx - SKIN_SIZE/2, SKIN_Y, SKIN_SIZE, SKIN_SIZE, 40, 44, 62);
        draw_skin(player[i].skin, cx - SKIN_SIZE/2, SKIN_Y);

        snprintf(line, sizeof(line), "SKIN %d / %d", player[i].skin + 1, PLAYER_SKINS);
        draw_text(line, cx, SKIN_Y + SKIN_SIZE + 40, 18, 150, 158, 190);

        draw_text("CONTROLS - CLICK TO CHANGE", cx, SKIN_Y + SKIN_SIZE + 184, 14, 150, 158, 190);
    }

    //is there a gamepad, and does anybody need one
    if(pad){
        snprintf(line, sizeof(line), "GAMEPAD CONNECTED: %s", pad);
        draw_text(line, 960, 846, 16, 110, 200, 130);
    }else if(gamepadPlayer != NO_PLAYER && gamepadPlayer != keyboardPlayer){
        snprintf(line, sizeof(line), "NO GAMEPAD CONNECTED - PLUG ONE IN FOR PLAYER %d", gamepadPlayer + 1);
        draw_text(line, 960, 846, 16, 240, 90, 80);
    }else{
        draw_text("NO GAMEPAD CONNECTED", 960, 846, 16, 150, 158, 190);
    }

    draw_text("ARROWS / D-PAD: SKIN      ENTER / START: PLAY      ESC: BACK",
              960, 1036, 14, 150, 158, 190);
}

void menu(){
    Button b;

    //start screen: the title picture, same as the game always opened with
    if(page == PAGE_START){
        screen(1);
        draw_text("SPACE: LEVEL EDITOR", 1700, 1050, 14, 255, 255, 255);
    }else{
        draw_setup();
    }

    for (int id = 0; id < BTN_COUNT; id++)
    {
        if(get_button(id, &b)){draw_button(id, &b);}
    }
}
