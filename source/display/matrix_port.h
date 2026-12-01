#ifndef MATRIX_PORT_H
#define MATRIX_PORT_H

#include <stdint.h>

enum { MATRIX_PIXELS = 64 };

typedef struct {
    uint8_t r, g, b;
} Pixel;

void matrix_port_init(void);
void matrix_port_write(const Pixel pixels[MATRIX_PIXELS]);

#endif
