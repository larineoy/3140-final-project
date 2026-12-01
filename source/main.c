#include "board.h"
#include "display.h"
#include "game.h"

int main(void)
{
    board_init();
    display_init();
    game_init();

    for (;;) {
        uint32_t now = board_millis();
        uint8_t edges = board_button_edges(now);

        if (game_state() == GAME_PLAYING) {
            if (edges & BUTTON_LEFT) {
                game_hit(GAME_LEFT, now);
            }
            if (edges & BUTTON_RIGHT) {
                game_hit(GAME_RIGHT, now);
            }
        } else if (edges & BUTTON_LEFT) {
            game_start(now);
        }

        game_update(now);
    }
}
