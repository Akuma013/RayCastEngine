#ifndef INPUT_H
#define INPUT_H

extern float delta_x;
extern float delta_y;
extern float pitch_sens;

extern float sensitivity;
extern int centerX;
extern int centerY;

extern float padLeftX;
extern float padLeftY;
extern int padRun;

/* Who each device drives, as an index into player[]. In single player both
 * are 0 unless the menu says otherwise, so the keyboard and the gamepad
 * move the same player like they always did. In co-op they are 0 and 1 one
 * way round or the other. NO_PLAYER = this device is not used in the game.
 * The menu's setup screen decides all of it. */
#define NO_PLAYER -1
extern int keyboardPlayer;   // keyboard + mouse
extern int gamepadPlayer;

void init_gamepad();
void update_gamepad();
const char *gamepad_name(void);   // NULL while no gamepad is connected

void SpecialDown(int key, int x, int y);
void SpecialUp(int key, int x, int y);

void ButtonDown(unsigned char key, int x, int y);
void ButtonUp(unsigned char key, int x, int y);

void MouseLook(int x, int y);
void mouse(int button, int state, int x, int y);
void MouseMove(int x, int y);




#endif