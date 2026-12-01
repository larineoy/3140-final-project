#include "display.h"
#include "matrix_port.h"

#include <stdbool.h>
#include <string.h>

/* Change these to match the corner test on your panel. */
enum { SERPENTINE = 1, FLIP_ROWS = 0, FLIP_COLS = 0, SWAP_AXES = 0 };
enum { BRIGHTNESS_LIMIT = 40 };

static Pixel frame[MATRIX_PIXELS];
static Pixel previous[MATRIX_PIXELS];
static bool frame_sent;

void display_init(void)
{
    matrix_port_init();
    frame_sent = false;
    display_clear();
    display_show();
}

void display_clear(void)
{
    memset(frame, 0, sizeof frame);
}

void display_pixel(uint8_t row, uint8_t col, uint8_t r, uint8_t g, uint8_t b)
{
    if (row >= DISPLAY_SIZE || col >= DISPLAY_SIZE) {
        return;
    }

    if (SWAP_AXES) {
        uint8_t temp = row;
        row = col;
        col = temp;
    }
    if (FLIP_ROWS) {
        row = DISPLAY_SIZE - 1 - row;
    }
    if (FLIP_COLS) {
        col = DISPLAY_SIZE - 1 - col;
    }
    if (SERPENTINE && (row % 2 != 0)) {
        col = DISPLAY_SIZE - 1 - col;
    }

    frame[row * DISPLAY_SIZE + col] = (Pixel){
        r * BRIGHTNESS_LIMIT / 255,
        g * BRIGHTNESS_LIMIT / 255,
        b * BRIGHTNESS_LIMIT / 255
    };
}

void display_show(void)
{
    if (frame_sent && memcmp(frame, previous, sizeof frame) == 0) {
        return;
    }

    matrix_port_write(frame);
    memcpy(previous, frame, sizeof frame);
    frame_sent = true;
}
