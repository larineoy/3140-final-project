#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

enum { BUTTON_LEFT = 1, BUTTON_RIGHT = 2 };

void board_init(void);
uint32_t board_millis(void);
/* Returns one bit per newly pressed button. */
uint8_t board_button_edges(uint32_t now_ms);
/* Waits using the free-running PIT, including with interrupts masked. */
void board_delay_us(uint32_t us);

#endif
