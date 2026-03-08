#ifndef GAME_H_
#define GAME_H_ 
#include "bitmap.h"

typedef enum {
	UP,
	DOWN,
} buttons_t;

void game_init();
void game_update(uint32_t buttons);
void game_render(bitmap_t display);

#endif // !GAME_H_
