#ifndef GAME_H
#define GAME_H

#include <stdint.h>

typedef enum {
    GAME_READY,
    GAME_PLAYING,
    GAME_FINISHED
} GameState;

enum { GAME_LEFT = 0, GAME_RIGHT = 1 };

void game_init(void);
void game_start(uint32_t time_ms);
/* Drain all timestamped inputs before calling game_update(). */
void game_hit(uint8_t lane, uint32_t time_ms);
void game_update(uint32_t time_ms);
GameState game_state(void);
uint32_t game_score(void);
uint32_t game_misses(void);

#endif
