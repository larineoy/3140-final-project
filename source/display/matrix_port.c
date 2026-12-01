#include "matrix_port.h"
#include "board.h"
#include "MKL46Z4.h"

/*
 * Reuse the Lab 2 one-pixel assembly primitive. Its packed argument is
 * passed through R0. Link led_lowlevel.s, which exports set_led.
 */
extern void write_lab2_pixel(uint32_t packed) __asm__("set_led");

#ifndef LAB2_RED_SHIFT
#define LAB2_RED_SHIFT 8
#endif
#ifndef LAB2_GREEN_SHIFT
#define LAB2_GREEN_SHIFT 16
#endif
#ifndef LAB2_BLUE_SHIFT
#define LAB2_BLUE_SHIFT 0
#endif

enum { DATA_PIN = 3, RESET_US = 300 };

void matrix_port_init(void)
{
    SIM->SCGC5 |= SIM_SCGC5_PORTE_MASK;
    PORTE->PCR[DATA_PIN] = PORT_PCR_MUX(1);
    PTE->PCOR = 1u << DATA_PIN;
    PTE->PDDR |= 1u << DATA_PIN;
    board_delay_us(RESET_US);
}

void matrix_port_write(const Pixel pixels[MATRIX_PIXELS])
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    for (unsigned i = 0; i < MATRIX_PIXELS; ++i) {
        uint32_t packed = ((uint32_t)pixels[i].r << LAB2_RED_SHIFT) |
                          ((uint32_t)pixels[i].g << LAB2_GREEN_SHIFT) |
                          ((uint32_t)pixels[i].b << LAB2_BLUE_SHIFT);
        write_lab2_pixel(packed);
    }
    PTE->PCOR = 1u << DATA_PIN;
    __set_PRIMASK(primask);
    board_delay_us(RESET_US);
}
