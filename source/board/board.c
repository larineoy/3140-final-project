#include "board.h"
#include "MKL46Z4.h"

#include <stdbool.h>

#ifndef RHYTHM_PIT_HZ
#define RHYTHM_PIT_HZ 15000000u
#endif

_Static_assert(RHYTHM_PIT_HZ % 1000000u == 0,
               "Set the PIT clock to an integer MHz");

enum {
    COUNTER_CHANNEL = 0,
    INTERRUPT_CHANNEL = 1,
    CYCLES_PER_MS = RHYTHM_PIT_HZ / 1000u,
    LEFT_PIN = 3,
    RIGHT_PIN = 12,
    DEBOUNCE_MS = 20
};

typedef struct {
    bool raw_pressed;
    bool stable_pressed;
    uint32_t changed_ms;
} Button;

static Button left;
static Button right;
static volatile uint32_t milliseconds;
static uint32_t last_counter;
static uint32_t leftover_cycles;

static void sample_clock(void)
{
    uint32_t count = PIT->CHANNEL[COUNTER_CHANNEL].CVAL;
    uint64_t cycles = (uint64_t)(last_counter - count) + leftover_cycles;
    last_counter = count;
    milliseconds += cycles / CYCLES_PER_MS;
    leftover_cycles = cycles % CYCLES_PER_MS;
}

void board_init(void)
{
    SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK;
    PORTC->PCR[LEFT_PIN] = PORT_PCR_MUX(1) | PORT_PCR_PE_MASK | PORT_PCR_PS_MASK;
    PORTC->PCR[RIGHT_PIN] = PORT_PCR_MUX(1) | PORT_PCR_PE_MASK | PORT_PCR_PS_MASK;
    PTC->PDDR &= ~((1u << LEFT_PIN) | (1u << RIGHT_PIN));

    SIM->SCGC6 |= SIM_SCGC6_PIT_MASK;
    PIT->MCR = PIT_MCR_FRZ_MASK;
    PIT->CHANNEL[COUNTER_CHANNEL].TCTRL = 0;
    PIT->CHANNEL[INTERRUPT_CHANNEL].TCTRL = 0;
    PIT->CHANNEL[COUNTER_CHANNEL].LDVAL = UINT32_MAX;
    PIT->CHANNEL[COUNTER_CHANNEL].TCTRL = PIT_TCTRL_TEN_MASK;
    /* Wait for the initial reload before taking the baseline. */
    while (PIT->CHANNEL[COUNTER_CHANNEL].CVAL == 0u) {
    }
    last_counter = PIT->CHANNEL[COUNTER_CHANNEL].CVAL;

    PIT->CHANNEL[INTERRUPT_CHANNEL].LDVAL = CYCLES_PER_MS - 1;
    PIT->CHANNEL[INTERRUPT_CHANNEL].TFLG = PIT_TFLG_TIF_MASK;
    NVIC_ClearPendingIRQ(PIT_IRQn);
    NVIC_EnableIRQ(PIT_IRQn);
    PIT->CHANNEL[INTERRUPT_CHANNEL].TCTRL = PIT_TCTRL_TIE_MASK | PIT_TCTRL_TEN_MASK;
}

void PIT_IRQHandler(void)
{
    if (PIT->CHANNEL[INTERRUPT_CHANNEL].TFLG & PIT_TFLG_TIF_MASK) {
        PIT->CHANNEL[INTERRUPT_CHANNEL].TFLG = PIT_TFLG_TIF_MASK;
        /* Measure elapsed cycles so a masked interrupt cannot drop game time. */
        sample_clock();
    }
}

uint32_t board_millis(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    sample_clock();
    uint32_t now = milliseconds;
    __set_PRIMASK(primask);
    return now;
}

void board_delay_us(uint32_t us)
{
    uint32_t start = PIT->CHANNEL[COUNTER_CHANNEL].CVAL;
    uint32_t cycles = us * (RHYTHM_PIT_HZ / 1000000u);
    while (start - PIT->CHANNEL[COUNTER_CHANNEL].CVAL < cycles) {
    }
}

static bool button_edge(Button *button, bool pressed, uint32_t now_ms)
{
    if (button->raw_pressed != pressed) {
        button->raw_pressed = pressed;
        button->changed_ms = now_ms;
    }
    if (button->stable_pressed == pressed ||
        now_ms - button->changed_ms < DEBOUNCE_MS) {
        return false;
    }

    button->stable_pressed = pressed;
    return pressed;
}

uint8_t board_button_edges(uint32_t now_ms)
{
    uint32_t inputs = PTC->PDIR;
    uint8_t edges = 0;
    if (button_edge(&left, (inputs & (1u << LEFT_PIN)) == 0, now_ms)) {
        edges |= BUTTON_LEFT;
    }
    if (button_edge(&right, (inputs & (1u << RIGHT_PIN)) == 0, now_ms)) {
        edges |= BUTTON_RIGHT;
    }
    return edges;
}
