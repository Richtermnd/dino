#ifndef BITMAP_H_
#define BITMAP_H_

#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

#define VERSION 1

#define BLACK 0
#define WHITE 1

typedef struct bitmap_s bitmap_t;

typedef void (*set_pixel_f)(bitmap_t bitmap, int x, int y, uint8_t value);
typedef uint8_t (*at_pixel_f)(bitmap_t bitmap, int x, int y);

struct bitmap_s {
    size_t width;
    size_t height;
    uint8_t *pixels;
    set_pixel_f set;
    at_pixel_f at;
};


bitmap_t bitmap_default(size_t width, size_t height, uint8_t *pixels);
bitmap_t bitmap_ssd1306(size_t width, size_t height, uint8_t *pixels);

bool bitmap_load(FILE *in, bitmap_t *bitmap);
bool bitmap_save(FILE *out, bitmap_t bitmap);

void bitmap_fill(bitmap_t bitmap);
void bitmap_clear(bitmap_t bitmap);

void bitmap_line(bitmap_t bitmap, int x1, int y1, int x2, int y2, uint8_t value);

void bitmap_rect(bitmap_t bitmap, int x, int y, int w, int h, uint8_t value);
void bitmap_fill_rect(bitmap_t bitmap, int x, int y, int w, int h, uint8_t value);

void bitmap_fill_circle(bitmap_t bitmap, int cx, int cy, int r, uint8_t value);
// TODO: void bitmap_circle(bitmap_t bitmap, int x, int y, int w, int h);

void bitmap_triangle(bitmap_t bitmap,
        int x1, int y1,
        int x2, int y2,
        int x3, int y3,
        uint8_t value);

void bitmap_fill_triangle(bitmap_t bitmap,
        int x1, int y1,
        int x2, int y2,
        int x3, int y3,
        uint8_t value);

typedef enum {
    BLEND_COVER,              // full overwrite
    BLEND_BLACK_TRANSPARENT,  // black on src is "transparent" and not overwrite pixels on dst
    BLEND_WHITE_TRANSPARENT,  // white on src is "transparent" and not overwrite pixels on dst
} blend_type_t;

void bitmap_place(bitmap_t dst, bitmap_t src, int x, int y, blend_type_t blend_type); 


#endif // !BITMAP_H_


#ifdef BITMAP_IMPLEMENTATION
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
#define abs(a) ((a) < 0 ? -(a) : (a))
#define swap(T, a, b) do { T t = b; b = a; a = t; } while (0)

void bitmap_set(bitmap_t bitmap, int x, int y, uint8_t value);
uint8_t bitmap_at(bitmap_t bitmap, int x, int y);

void bitmap_ssd1306_set(bitmap_t bitmap, int x, int y, uint8_t value);
uint8_t bitmap_ssd1306_at(bitmap_t bitmap, int x, int y);

void to_raw_bitmap(bitmap_t bitmap, uint8_t *dst);
void from_raw_bitmap(bitmap_t bitmap, uint8_t *src);

bool check_bounds(bitmap_t bitmap, int x, int y) {
    return x >= 0 && x < bitmap.width && y >= 0 && y < bitmap.height;
}

bitmap_t bitmap_default(size_t width, size_t height, uint8_t *pixels) {
    return (bitmap_t){
        .width = width,
        .height = height,
        .pixels = pixels,
        .set = bitmap_set,
        .at = bitmap_at,
    };
}
bitmap_t bitmap_ssd1306(size_t width, size_t height, uint8_t *pixels) {
    return (bitmap_t){
        .width = width,
        .height = height,
        .pixels = pixels,
        .set = bitmap_ssd1306_set,
        .at = bitmap_ssd1306_at,
    };
}

bool bitmap_load(FILE *in, bitmap_t *bitmap) {
    uint8_t version;
    fread(&version, sizeof(uint8_t), 1, in);
    if (version > VERSION) {
        printf("expected version <=%zu, got %zu\n", VERSION, version);
        return false;
    }
    fread(&bitmap->width, sizeof(uint32_t), 1, in);
    fread(&bitmap->height, sizeof(uint32_t), 1, in);

    printf("%zu\n", bitmap->width);
    printf("%zu\n", bitmap->height);
    size_t total = bitmap->width * bitmap->height / 8;
    uint8_t *buffer = (uint8_t *)calloc(total, 1);
    if (buffer == NULL) {
        printf("failed to allocate buffer: %s\n", strerror(errno));
        return false;
    }

    size_t n = fread(buffer, sizeof(uint8_t), total, in);
    if (n < total) {
        printf("readed %zu expected %zu\n", n, total);
        return false;
    }

    bitmap->pixels = (uint8_t *)calloc(total, 1);
    if (bitmap->pixels == NULL) {
        printf("failed to allocate memory for bitmap\n");
        return false;
    }

    from_raw_bitmap(*bitmap, buffer);
    free(buffer);
    return true;
}


bool bitmap_save(FILE *out, bitmap_t bitmap) {
    uint8_t version = VERSION;
    fwrite(&version, sizeof(uint8_t), 1, out);
    fwrite(&bitmap.width, sizeof(uint32_t), 1, out);
    fwrite(&bitmap.height, sizeof(uint32_t), 1, out);

    size_t total = bitmap.width * bitmap.height / 8;
    uint8_t *buffer = (uint8_t *)calloc(total, 1);
    if (buffer == NULL)
        return false;
    to_raw_bitmap(bitmap, buffer);
    size_t n = fwrite(buffer, sizeof(uint8_t), total, out);
    free(buffer);
    return n == total;
}

void bitmap_set(bitmap_t bitmap, int x, int y, uint8_t value) {
    if (!check_bounds(bitmap, x, y)) return;

    size_t true_index = y * bitmap.width + x;
    size_t byte_index = true_index / 8;
    size_t bit_offset = true_index % 8;
    
    if (value) {
        bitmap.pixels[byte_index] |= (1 << bit_offset);
    } else {
        bitmap.pixels[byte_index] &= ~(1 << bit_offset);
    }
}

uint8_t bitmap_at(bitmap_t bitmap, int x, int y) {
    if (!check_bounds(bitmap, x, y)) return 0;

    size_t true_index = y * bitmap.width + x;
    size_t byte_index = true_index / 8;
    size_t bit_offset = true_index % 8;
    return (bitmap.pixels[byte_index] >> bit_offset) & 1;
}

void bitmap_ssd1306_set(bitmap_t bitmap, int x, int y, uint8_t value) {
    if (!check_bounds(bitmap, x, y)) return;

    int page = y / 8;
    int bit_offset = y % 8;
    int index = (page * 128 + x);
    
    if (value) {
        bitmap.pixels[index] |= (1 << bit_offset);
    } else {
        bitmap.pixels[index] &= ~(1 << bit_offset);
    }
}

uint8_t bitmap_ssd1306_at(bitmap_t bitmap, int x, int y) {

    if (!check_bounds(bitmap, x, y)) return 0;

    int page = y / 8;
    int bit_offset = y % 8;
    int index = (page * 128 + x);
    return (bitmap.pixels[index] >> bit_offset) & 1;
}

void bitmap_fill(bitmap_t bitmap) {
    for (int x = 0; x < bitmap.width; x++)
        for (int y = 0; y < bitmap.height; y++)
            bitmap.set(bitmap, x, y, WHITE);
}

void bitmap_clear(bitmap_t bitmap) {
    for (int x = 0; x < bitmap.width; x++)
        for (int y = 0; y < bitmap.height; y++)
            bitmap.set(bitmap, x, y, BLACK);
}

void bitmap_line(bitmap_t bitmap, int x1, int y1, int x2, int y2, uint8_t value) {
    int dx = x2 - x1;
    int dy = y2 - y1;

    if (dx == 0) {
        for (int i = min(y1, y2); i <= max(y1, y2); i++) {
            bitmap.set(bitmap, x1, i, value);
        }
        return;
    }

    // y = kx + c
    float k = (float)dy / dx; // k = dy / dx
    int c = y1 - k * x1;      // c = y - kx

    if (abs(dx) > abs(dy)) { // drawing line by x is more precise
        // from left to right
        if (x1 > x2) {
            swap(int, x1, x2);
            swap(int, y1, y2);
        }
        // y = kx + c
        for (int x = x1; x <= x2; x++) {
            int y = k*x+c;
            bitmap.set(bitmap, x, y, value);
        }
    } else { // drawing line by y is more precise
        // from top to bottom (top is y=0)
        if (y1 > y2) {
            swap(int, x1, x2);
            swap(int, y1, y2);
        }
        // x = (y - c) / k
        for (int y = y1; y <= y2; y++) {
            int x = (float)(y - c) / k;
            bitmap.set(bitmap, x, y, value);
        }
    }
}

void bitmap_rect(bitmap_t bitmap, int x, int y, int w, int h, uint8_t value) {
    int x1 = x;
    int x2 = x+w;
    int y1 = y;
    int y2 = y+h;
	bitmap_line(bitmap, x1, y1, x2, y1, value); // top
	bitmap_line(bitmap, x1, y2, x2, y2, value); // bottom
	bitmap_line(bitmap, x1, y1, x1, y2, value); // left
	bitmap_line(bitmap, x2, y1, x2, y2, value); // right

}

void bitmap_fill_rect(bitmap_t bitmap, int x, int y, int w, int h, uint8_t value) {
    int x1 = x;
    int x2 = x+w;
    int y1 = y;
    int y2 = y+h;
    for (x = x1; x <= x2; x++) {
        for (y = y1; y <= y2; y++) {
            bitmap.set(bitmap, x, y, value);
        }
    }
}

void bitmap_fill_circle(bitmap_t bitmap, int cx, int cy, int r, uint8_t value) {
    int x1 = cx - r;
    int x2 = cx+r;
    int y1 = cy-r;
    int y2 = cy+r;

    int dx, dy;
    for (int x = x1; x <= x2; x++) {
        for (int y = y1; y <= y2; y++) {
            dx = cx - x;
            dy = cy - y;
            if (dx*dx+dy*dy <= r*r)
                bitmap.set(bitmap, x, y, value);
        }
    }
}

void bitmap_place(bitmap_t dst, bitmap_t src, int x, int y, blend_type_t blend_type) {
    int x1 = x;
    int x2 = x+src.width;
    int y1 = y;
    int y2 = y+src.height;
    uint8_t src_at;
    for (int x = x1; x <= x2; x++) {
        for (int y = y1; y <= y2; y++) {
            switch (blend_type) {
            case BLEND_COVER:
                dst.set(dst, x, y, src.at(src, x-x1, y-y1));
                break;
            case BLEND_BLACK_TRANSPARENT:
                src_at = src.at(src, x-x1, y-y1);
                if (src_at == 1) {
                    dst.set(dst, x, y, 1);
                }
                break;
            case BLEND_WHITE_TRANSPARENT:
                src_at = src.at(src, x-x1, y-y1);
                if (src_at == 0) {
                    dst.set(dst, x, y, 0);
                }
                break;
            }
        }
    }
}

void bitmap_triangle(bitmap_t bitmap,
    int x1, int y1,
    int x2, int y2,
    int x3, int y3,
    uint8_t value
) {
    bitmap_line(bitmap, x1, y1, x2, y2, value);
    bitmap_line(bitmap, x1, y1, x3, y3, value);
    bitmap_line(bitmap, x2, y2, x3, y3, value);
}

void bitmap_fill_triangle(bitmap_t bitmap,
        int x1, int y1,
        int x2, int y2,
        int x3, int y3,
        uint8_t value
) {
    if (y1 > y2) {
        swap(int, x1, x2);
        swap(int, y1, y2);
    }
    if (y1 > y3) {
        swap(int, x1, x3);
        swap(int, y1, y3);
    }
    if (y2 > y3) {
        swap(int, x2, x3);
        swap(int, y2, y3);
    }

    float k12 = (float)(y2 - y1)/(x2-x1);
    int c12 = y1 - k12*x1;
    float k13 = (float)(y3 - y1)/(x3-x1);
    int c13 = y1 - k13*x1;
    float k23 = (float)(y3 - y2)/(x3-x2);
    int c23 = y2 - k23*x2;

    for (int y = y1; y <= y2; y++) {
        int l12_x = (float)(y - c12) / k12;
        int l13_x = (float)(y - c13) / k13;
        for (int x = min(l12_x, l13_x); x <= max(l12_x, l13_x); x++)
            bitmap.set(bitmap, x, y, value);
    }
    for (int y = y2; y <= y3; y++) {
        int l23_x = (float)(y - c23) / k23;
        int l13_x = (float)(y - c13) / k13;
        for (int x = min(l23_x, l13_x); x <= max(l23_x, l13_x); x++)
            bitmap.set(bitmap, x, y, value);
    }
}

void to_raw_bitmap(bitmap_t bitmap, uint8_t *dst) {
    memset(dst, 0, bitmap.width * bitmap.height / 8);
    for (int x = 0; x < bitmap.width; x++) {
        for (int y = 0; y < bitmap.height; y++) {
            size_t true_index = y * bitmap.width + x;
            size_t byte_index = true_index / 8;
            size_t bit_offset = true_index % 8;
            int value  = bitmap.at(bitmap, x, y);
            if (value)
                dst[byte_index] |= (1 << bit_offset);
        }
    }
}

void from_raw_bitmap(bitmap_t bitmap, uint8_t *src) {
    for (int x = 0; x < bitmap.width; x++) {
        for (int y = 0; y < bitmap.height; y++) {
            size_t true_index = y * bitmap.width + x;
            size_t byte_index = true_index / 8;
            size_t bit_offset = true_index % 8;
            int value = src[byte_index] >> bit_offset & 1;
            bitmap.set(bitmap, x, y, value);
        }
    }
}

#endif // BITMAP_IMPLEMENTATION
