#include "game.h"
#include "display.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

enum {
    ROUND_MS = 30000,
    PERFECT_MS = 100,
    HIT_MS = 200,
    TARGET_ROW = 6,
    STEP_MS = 125,
    TRAVEL_MS = TARGET_ROW * STEP_MS,
    FRAME_MS = 20
};

typedef struct {
    uint16_t time_ms;
    uint8_t lane;
} Note;

static const Note chart[] = {
    {1000, GAME_LEFT},  {2000, GAME_RIGHT}, {3000, GAME_LEFT},
    {4000, GAME_RIGHT}, {4500, GAME_RIGHT}, {5000, GAME_LEFT},
    {6000, GAME_LEFT},  {6000, GAME_RIGHT}, {7000, GAME_RIGHT},
    {8000, GAME_LEFT},  {8500, GAME_RIGHT}, {9000, GAME_LEFT},
    {10000, GAME_LEFT}, {10500, GAME_RIGHT}, {11000, GAME_RIGHT},
    {12000, GAME_LEFT}, {12000, GAME_RIGHT}, {13000, GAME_RIGHT},
    {14000, GAME_LEFT}, {14500, GAME_RIGHT}, {15000, GAME_LEFT},
    {16000, GAME_RIGHT}, {16500, GAME_LEFT}, {17000, GAME_RIGHT},
    {18000, GAME_LEFT}, {18000, GAME_RIGHT}, {19000, GAME_LEFT},
    {20000, GAME_RIGHT}, {20500, GAME_LEFT}, {21000, GAME_RIGHT},
    {22000, GAME_LEFT}, {22500, GAME_RIGHT}, {23000, GAME_LEFT},
    {24000, GAME_LEFT}, {24000, GAME_RIGHT}, {25000, GAME_RIGHT},
    {26000, GAME_LEFT}, {26500, GAME_RIGHT}, {27000, GAME_LEFT},
    {28000, GAME_RIGHT}, {28500, GAME_LEFT}, {29000, GAME_LEFT},
    {29000, GAME_RIGHT}
};
enum { NOTE_COUNT = sizeof chart / sizeof chart[0] };

typedef enum { PENDING, HIT, MISSED } NoteState;

static NoteState notes[NOTE_COUNT];
static GameState state;
static uint32_t start_ms;
static uint32_t score;
static uint32_t misses;
static uint32_t last_frame;

static const uint8_t digits[10][5] = {
    {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7},
    {7, 1, 7, 1, 7}, {5, 5, 7, 1, 1}, {7, 4, 7, 1, 7},
    {7, 4, 7, 5, 7}, {7, 1, 1, 1, 1}, {7, 5, 7, 5, 7},
    {7, 5, 7, 1, 7}
};

static void draw_digit(uint8_t digit, uint8_t left)
{
    for (uint8_t row = 0; row < 5; ++row) {
        for (uint8_t col = 0; col < 3; ++col) {
            if (digits[digit][row] & (4u >> col)) {
                display_pixel(row + 1, left + col, 40, 255, 70);
            }
        }
    }
}

static void draw_score(void)
{
    display_clear();
    if (score >= 10) {
        draw_digit(score / 10, 0);
        draw_digit(score % 10, 4);
    } else {
        draw_digit(score, 2);
    }
    display_show();
}

static void draw_target(void)
{
    for (uint8_t col = 0; col < DISPLAY_SIZE; ++col) {
        display_pixel(TARGET_ROW, col, 100, 80, 0);
    }
}

static void draw_playfield(uint32_t elapsed)
{
    display_clear();
    draw_target();

    for (size_t i = 0; i < NOTE_COUNT; ++i) {
        uint32_t target_ms = chart[i].time_ms;
        uint32_t spawn_ms = target_ms - TRAVEL_MS;
        if (notes[i] != PENDING || elapsed < spawn_ms || elapsed > target_ms + HIT_MS) {
            continue;
        }

        uint32_t row = (elapsed - spawn_ms) / STEP_MS;
        if (row >= DISPLAY_SIZE) {
            continue;
        }

        uint8_t lane = chart[i].lane;
        uint8_t first_col = lane == GAME_LEFT ? 1 : 5;
        for (uint8_t col = first_col; col < first_col + 2; ++col) {
            if (lane == GAME_LEFT) {
                display_pixel(row, col, 0, 170, 255);
            } else {
                display_pixel(row, col, 255, 0, 160);
            }
        }
    }
    display_show();
}

void game_init(void)
{
    state = GAME_READY;
    score = 0;
    misses = 0;
    display_clear();
    draw_target();
    display_show();
}

void game_start(uint32_t time_ms)
{
    if (state == GAME_PLAYING) {
        return;
    }

    memset(notes, 0, sizeof notes);
    start_ms = time_ms;
    last_frame = time_ms;
    score = 0;
    misses = 0;
    state = GAME_PLAYING;
    draw_playfield(0);
}

void game_hit(uint8_t lane, uint32_t time_ms)
{
    uint32_t elapsed = time_ms - start_ms;
    if (state != GAME_PLAYING || lane > GAME_RIGHT || elapsed >= ROUND_MS) {
        return;
    }

    size_t best = NOTE_COUNT;
    uint32_t best_error = HIT_MS + 1;
    for (size_t i = 0; i < NOTE_COUNT; ++i) {
        if (notes[i] != PENDING || chart[i].lane != lane) {
            continue;
        }

        uint32_t target = chart[i].time_ms;
        uint32_t error = elapsed >= target ? elapsed - target : target - elapsed;
        if (error < best_error) {
            best = i;
            best_error = error;
        }
    }

    if (best != NOTE_COUNT) {
        notes[best] = HIT;
        score += best_error <= PERFECT_MS ? 2 : 1;
    }
}

void game_update(uint32_t time_ms)
{
    if (state != GAME_PLAYING) {
        return;
    }

    uint32_t elapsed = time_ms - start_ms;
    for (size_t i = 0; i < NOTE_COUNT; ++i) {
        if (notes[i] == PENDING && elapsed > (uint32_t)chart[i].time_ms + HIT_MS) {
            notes[i] = MISSED;
            ++misses;
        }
    }

    if (elapsed >= ROUND_MS) {
        state = GAME_FINISHED;
        draw_score();
        return;
    }

    if (time_ms - last_frame >= FRAME_MS) {
        last_frame = time_ms;
        draw_playfield(elapsed);
    }
}

GameState game_state(void) { return state; }
uint32_t game_score(void) { return score; }
uint32_t game_misses(void) { return misses; }
