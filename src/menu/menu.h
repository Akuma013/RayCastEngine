#ifndef MENU_H
#define MENU_H

/* The menu is two screens, both shown while gameState == STATE_MENU:
 *   start  the title picture with the 1 PLAYER / 2 PLAYERS buttons on it
 *   setup  skin and controls for every player, then PLAY
 */
void menu();                        // draws the screen that is up, every frame
void menu_open();                   // go to the start screen, from anywhere
void menu_click(int x, int y);      // left click, x y in window pixels
void menu_hover(int x, int y);      // mouse moved, x y in window pixels
void menu_key(unsigned char key);   // key pressed while the menu is up

void menu_skin(int who, int dir);   // setup: next (1) or previous (-1) skin for player[who]
void menu_play();                   // setup: start a new game with what was picked



#endif
