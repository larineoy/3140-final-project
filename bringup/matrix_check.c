/* Define RHYTHM_MATRIX_CHECK and exclude main.c for this bring-up program. */
#ifdef RHYTHM_MATRIX_CHECK
#include "board.h"
#include "display.h"

int main(void)
{
    board_init();
    display_init();
    display_pixel(0, 0, 255, 0, 0);
    display_pixel(0, 7, 0, 255, 0);
    display_pixel(7, 0, 0, 0, 255);
    display_pixel(7, 7, 255, 255, 255);
    /* An asymmetric marker makes the odd-row direction visible. */
    display_pixel(1, 0, 255, 120, 0);
    display_show();

    for (;;) {
    }
}
#endif
