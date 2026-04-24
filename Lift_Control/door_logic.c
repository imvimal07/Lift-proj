/*
 * door_logic.c
 *
 *  Created on: Apr 16, 2026
 *      Author: vimal
 */

#include "door_logic.h"
//#include "timers.h"
//#include "hps_fpga_mmio.h"
#include "_stub/timers.h"
#include "_stub/mmio.h"

#define DOOR_OPEN_TIME_MS    1500u
#define DOOR_CLOSE_TIME_MS   1500u
#define DOOR_DWELL_MS        3000u
#define DOOR_HOLD_EXTEND_MS  3000u

static door_state_t state;
static timer_t      door_timer;
static bool         cycle_complete_edge;

void door_init(void) {
    state = DOOR_CLOSED;
    cycle_complete_edge = false;
    timer_init(&door_timer);
    mmio_set_door(false);
}

void door_open_request(void) {
    if (state == DOOR_CLOSED || state == DOOR_CLOSING) {
        state = DOOR_OPENING;
        timer_start(&door_timer, DOOR_OPEN_TIME_MS);
        mmio_set_door(true);
        cycle_complete_edge = false;
    }
}

void door_hold_request(void) {
    if (state == DOOR_OPEN) {
        timer_start(&door_timer, DOOR_HOLD_EXTEND_MS);
    } else if (state == DOOR_CLOSING) {
        state = DOOR_OPENING;
        timer_start(&door_timer, DOOR_OPEN_TIME_MS);
        mmio_set_door(true);
    }
}

void door_force_close_request(void) {
    if (state == DOOR_OPEN) {
        state = DOOR_CLOSING;
        timer_start(&door_timer, DOOR_CLOSE_TIME_MS);
        mmio_set_door(false);
    }
}

void door_tick_1ms(void) {
    if (!timer_expired(&door_timer)) return;

    switch (state) {
        case DOOR_OPENING:
            state = DOOR_OPEN;
            timer_start(&door_timer, DOOR_DWELL_MS);
            break;
        case DOOR_OPEN:
            state = DOOR_CLOSING;
            timer_start(&door_timer, DOOR_CLOSE_TIME_MS);
            mmio_set_door(false);
            break;
        case DOOR_CLOSING:
            state = DOOR_CLOSED;
            cycle_complete_edge = true;
            break;
        case DOOR_CLOSED:
        default:
            break;
    }
}

bool          door_is_closed(void)        { return state == DOOR_CLOSED; }
door_state_t  door_get_state(void)        { return state; }
bool          door_cycle_complete(void) {
    if (cycle_complete_edge) { cycle_complete_edge = false; return true; }
    return false;
}


