#include <stdio.h>
#include <math.h>
#include "bitmap.h"
#include "game.h"
#include "dino_bitmap.h"
#include "dino_down_bitmap.h"
#include "landscape_bitmap.h"
#include "cactus_bitmap.h"
#include "bird_bitmap.h"

#define DINO_JUMP_DURATION 8
#define DINO_JUMP_HEIGHT 24
#define GROUND_Y 56
#define SCROLL_SPEED 8

typedef enum { RUN, LOSE } game_state_t;

typedef struct {
	game_state_t state;
	uint32_t frames;
	uint32_t last_obstacle_spawn;
	uint32_t delay;
} game_t;

game_t game = {0};

typedef struct {
	int x;
	int y;
	bitmap_t bitmap;
} sprite_t;

sprite_t landscape = {0};

typedef struct {
	int x;
	int y;
	bitmap_t bitmap;
	bitmap_t up;
	bitmap_t down;
	uint32_t jump_start;
} dino_t;

dino_t dino = {0};
sprite_t cactuses[5];
sprite_t birds[5];

bitmap_t load_bitmap(uint8_t *pixels, size_t len) {
	bitmap_t bitmap = bitmap_default(0, 0, NULL);
    FILE *f = fmemopen(pixels, len, "rb");
    if (!bitmap_load(f, &bitmap))
		abort();
    fclose(f);
	return bitmap;
}

int get_free_cactus() {
	for (int i = 0; i < 5; i++) {
		if (cactuses[i].x < 0)
			return i;
	}
	return -1;
}
int get_free_bird() {
	for (int i = 0; i < 5; i++) {
		if (birds[i].x < 0)
			return i;
	}
	return -1;
}

void spawn_obstacle() {
	if (game.frames - game.last_obstacle_spawn < game.delay)
		return;

	if (rand() % 2) {
		int index = get_free_cactus();
		if (index < 0)
			return;
		cactuses[index].x = 128;
	} else {
		int index = get_free_bird();
		if (index < 0)
			return;
		birds[index].x = 128;
		birds[index].y = rand() % 2 ? 14 : 6;
	}
	game.last_obstacle_spawn = game.frames;
	game.delay = 20 + rand() % 30;
}

void game_init() {
	dino.x = 0;
	dino.y = 0;
    dino.up = load_bitmap(dino_bitmap, dino_bitmap_len);
    dino.down = load_bitmap(dino_down_bitmap, dino_down_bitmap_len);
	dino.bitmap = dino.up;

	landscape.x = 0;
	landscape.y = 0;
    landscape.bitmap = load_bitmap(landscape_bitmap, landscape_bitmap_len);

	cactuses[0].bitmap = load_bitmap(cactus_bitmap, cactus_bitmap_len);
	cactuses[0].x = -1000;
	cactuses[0].y = GROUND_Y - cactuses[0].bitmap.height;

	for (int i = 1; i < 5; i++) {
		cactuses[i].x = -1000;
		cactuses[i].y = GROUND_Y - cactuses[0].bitmap.height;
		cactuses[i].bitmap = cactuses[0].bitmap;
	}

	birds[0].bitmap = load_bitmap(bird_bitmap, bird_bitmap_len);
	birds[0].x = -1000;
	birds[0].y = 12;

	for (int i = 1; i < 5; i++) {
		birds[i].x = -1000;
		birds[i].y = 12;
		birds[i].bitmap = birds[0].bitmap;
	}
}

void dino_jump() {
	uint32_t td = game.frames - dino.jump_start;
	float percent = (float)td / DINO_JUMP_DURATION;
	dino.y = GROUND_Y - dino.bitmap.height - (int)(DINO_JUMP_HEIGHT * sinf(percent * M_PI));
}

int check_collision(sprite_t obstacle) {
    int dino_right = dino.x + dino.bitmap.width;
    int dino_bottom = dino.y + dino.bitmap.height;
    int cactus_right = obstacle.x + obstacle.bitmap.width;
    int cactus_bottom = obstacle.y + obstacle.bitmap.height;
    
    if (dino.x < cactus_right && 
        dino_right > obstacle.x && 
        dino.y < cactus_bottom && 
        dino_bottom > obstacle.y) {
        return 1;
    }
    return 0;
}

void game_update(uint32_t buttons) {
	game.frames += 1;

	dino.bitmap = dino.up;
	if (buttons & (1 << UP))
		if (game.frames - dino.jump_start > DINO_JUMP_DURATION)
			dino.jump_start = game.frames;

	if (game.frames - dino.jump_start <= DINO_JUMP_DURATION) {
		dino_jump();
	} else if (buttons & (1 << DOWN)) {
		dino.bitmap = dino.down;
		dino.y = GROUND_Y - dino.bitmap.height;
	} else {
		dino.y = GROUND_Y - dino.bitmap.height;
	}

	spawn_obstacle();
	landscape.x = (landscape.x - SCROLL_SPEED / 2) % 128;

	for (int i = 1; i < 5; i++) {
		cactuses[i].x -= SCROLL_SPEED;
	}
	for (int i = 1; i < 5; i++) {
		birds[i].x -= SCROLL_SPEED;
	}

	for (int i = 1; i < 5; i++) {
		if (check_collision(cactuses[i])) {
			printf("xdd\n");
		}
	}
	for (int i = 1; i < 5; i++) {
		if (check_collision(birds[i])) {
			printf("xdd\n");
		}
	}
}

void game_render(bitmap_t display) {
	bitmap_clear(display);
	bitmap_place(display, landscape.bitmap, landscape.x, landscape.y, BLEND_BLACK_TRANSPARENT);
	bitmap_place(display, landscape.bitmap, landscape.x + display.width, landscape.y, BLEND_BLACK_TRANSPARENT);
	bitmap_place(display, dino.bitmap, dino.x, dino.y, BLEND_BLACK_TRANSPARENT);
	for (int i = 1; i < 5; i++) {
		bitmap_place(display, cactuses[i].bitmap, cactuses[i].x, cactuses[i].y, BLEND_BLACK_TRANSPARENT);
	}
	for (int i = 1; i < 5; i++) {
		bitmap_place(display, birds[i].bitmap, birds[i].x, birds[i].y, BLEND_BLACK_TRANSPARENT);
	}
}
