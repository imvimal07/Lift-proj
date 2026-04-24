/*
 * lift_logic.c
 *
 *  Created on: Apr 16, 2026
 *      Author: vimal
 */

#include "lift_logic.h"
#include "door_logic.h"
#include "timers.h"
#include "hps_fpga_mmio.h"

#define TRAVEL_PER_FLOOR_MS  2000u

static lift_state_t     state;
static lift_direction_t direction;
static uint8_t          current_floor;

static uint16_t         car_calls, hall_up_calls, hall_down_calls;
static bool             emergency_latched;
static timer_t          travel_timer;

/* ---------- helpers ---------- */
static uint16_t any_mask(void) {
    return car_calls | hall_up_calls | hall_down_calls;
}
static bool any_request_above(uint8_t f) {
    if (f >= TOP_FLOOR) return false;
    return (any_mask() & (uint16_t)~((1u << (f + 1)) - 1u)) != 0;
}
static bool any_request_below(uint8_t f) {
    if (f == 0) return false;
    return (any_mask() & (uint16_t)((1u << f) - 1u)) != 0;
}
static bool should_stop_here(uint8_t f, lift_direction_t dir) {
    uint16_t bit = (uint16_t)(1u << f);
    if (car_calls & bit) return true;
    if (dir == DIR_UP   && (hall_up_calls   & bit)) return true;
    if (dir == DIR_DOWN && (hall_down_calls & bit)) return true;
    if (dir == DIR_UP   && f == TOP_FLOOR    && (hall_down_calls & bit)) return true;
    if (dir == DIR_DOWN && f == GROUND_FLOOR && (hall_up_calls   & bit)) return true;
    return false;
}
static void clear_calls_at(uint8_t f, lift_direction_t dir) {
    uint16_t mask = (uint16_t)~(1u << f);
    car_calls &= mask;
    if (dir == DIR_UP   || dir == DIR_NONE) hall_up_calls   &= mask;
    if (dir == DIR_DOWN || dir == DIR_NONE) hall_down_calls &= mask;
}
static lift_direction_t decide_next_direction(void) {
    if (direction == DIR_UP) {
        if (any_request_above(current_floor)) return DIR_UP;
        if (any_request_below(current_floor)) return DIR_DOWN;
    } else if (direction == DIR_DOWN) {
        if (any_request_below(current_floor)) return DIR_DOWN;
        if (any_request_above(current_floor)) return DIR_UP;
    } else {
        if (any_request_above(current_floor)) return DIR_UP;
        if (any_request_below(current_floor)) return DIR_DOWN;
    }
    return DIR_NONE;
}

/* ---------- lifecycle ---------- */
void lift_init(void) {
    state = LIFT_IDLE;
    direction = DIR_NONE;
    current_floor = GROUND_FLOOR;
    car_calls = hall_up_calls = hall_down_calls = 0;
    emergency_latched = false;
    timer_init(&travel_timer);
    door_init();
    mmio_set_motor(DIR_NONE);
}

/* ---------- events in ---------- */
void lift_request_floor(uint8_t floor, request_type_t t) {
    if (emergency_latched || floor >= NUM_FLOORS) return;
    uint16_t bit = (uint16_t)(1u << floor);
    switch (t) {
        case REQ_CAR:       car_calls       |= bit;                            break;
        case REQ_HALL_UP:   if (floor < TOP_FLOOR)    hall_up_calls   |= bit;  break;
        case REQ_HALL_DOWN: if (floor > GROUND_FLOOR) hall_down_calls |= bit;  break;
    }
}

void lift_emergency_assert(bool active) {
    if (active) {
        emergency_latched = true;
    } else if (state == LIFT_EMERGENCY) {
        car_calls = hall_up_calls = hall_down_calls = 0;
        emergency_latched = false;
        door_open_request();
        state = LIFT_DOOR_CYCLE;
        direction = DIR_NONE;
    }
}

/* ---------- safety gate ---------- */
static bool safety_check(void) {
    if ((state == LIFT_MOVING_UP || state == LIFT_MOVING_DOWN) && !door_is_closed()) {
        emergency_latched = true;
    }
    if (emergency_latched) {
        if (state != LIFT_EMERGENCY) {
            mmio_set_motor(DIR_NONE);
            timer_stop(&travel_timer);
            direction = DIR_NONE;
            state = LIFT_EMERGENCY;
        }
        return false;
    }
    return true;
}

/* ---------- main tick ---------- */
void lift_tick_1ms(void) {
    door_tick_1ms();
    if (!safety_check()) return;

    switch (state) {

    case LIFT_IDLE:
        if (should_stop_here(current_floor, DIR_NONE) ||
            ((hall_up_calls | hall_down_calls) & (1u << current_floor))) {
            clear_calls_at(current_floor, DIR_NONE);
            door_open_request();
            state = LIFT_DOOR_CYCLE;
        } else {
            lift_direction_t d = decide_next_direction();
            if (d != DIR_NONE) {
                direction = d;
                state = (d == DIR_UP) ? LIFT_MOVING_UP : LIFT_MOVING_DOWN;
                mmio_set_motor(d);
                timer_start(&travel_timer, TRAVEL_PER_FLOOR_MS);
            }
        }
        break;

    case LIFT_MOVING_UP:
    case LIFT_MOVING_DOWN:
        if (timer_expired(&travel_timer)) {
            current_floor = (state == LIFT_MOVING_UP)
                          ? (uint8_t)(current_floor + 1)
                          : (uint8_t)(current_floor - 1);

            if (should_stop_here(current_floor, direction)) {
                clear_calls_at(current_floor, direction);
                mmio_set_motor(DIR_NONE);
                door_open_request();
                state = LIFT_DOOR_CYCLE;
            } else if ((direction == DIR_UP   && current_floor == TOP_FLOOR) ||
                       (direction == DIR_DOWN && current_floor == GROUND_FLOOR)) {
                mmio_set_motor(DIR_NONE);
                direction = DIR_NONE;
                state = LIFT_IDLE;
            } else {
                timer_start(&travel_timer, TRAVEL_PER_FLOOR_MS);
            }
        }
        break;

    case LIFT_DOOR_CYCLE:
        if (door_cycle_complete()) {
            lift_direction_t d = decide_next_direction();
            if (d == DIR_NONE) {
                direction = DIR_NONE;
                state = LIFT_IDLE;
            } else {
                direction = d;
                state = (d == DIR_UP) ? LIFT_MOVING_UP : LIFT_MOVING_DOWN;
                mmio_set_motor(d);
                timer_start(&travel_timer, TRAVEL_PER_FLOOR_MS);
            }
        }
        break;

    case LIFT_EMERGENCY:
        /* wait for explicit clear */
        break;
    }
}

/* ---------- getters ---------- */
lift_state_t     lift_get_state(void)         { return state; }
lift_direction_t lift_get_direction(void)     { return direction; }
uint8_t          lift_get_current_floor(void) { return current_floor; }
uint16_t         lift_get_pending_mask(void)  { return any_mask(); }



