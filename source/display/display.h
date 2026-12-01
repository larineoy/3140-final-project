#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

enum { DISPLAY_SIZE = 8 };

void display_init(void);
void display_clear(void);
void display_pixel(uint8_t row, uint8_t col, uint8_t r, uint8_t g, uint8_t b);
void display_show(void);

#endif
