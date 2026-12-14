// keypad and rgb led stuff

#ifndef io_hal_h
#define io_hal_h

void keypad_start(void);
char keypad_read(void);   // gives back the key pressed or 0 if nothing

void rgb_start(void);
void rgb_set(int r, int g, int b);
void rgb_blue(void);
void rgb_green(void);
void rgb_red(void);
void rgb_off(void);

#endif
