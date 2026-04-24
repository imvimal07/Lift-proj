/*
 * lift_logic.h
 *
 *  Created on: Apr 16, 2026
 *      Author: vimal
 */

#ifndef LIFT_LOGIC_H_
#define LIFT_LOGIC_H_

#include <stdint.h>
#include <stdbool.h>

#define NUM_FLOORS    4
#define GROUND_FLOOR  0
#define TOP_FLOOR     (NUM_FLOORS - 1)

typedef enum {
    LIFT_IDLE,
    LIFT_DOOR_CYCLE,
    LIFT_MOVING_UP,
    LIFT_MOVING_DOWN,
    LIFT_EMERGENCY
} lift_state_t;

typedef enum {
    DIR_NONE = 0,
    DIR_UP   = 1,
    DIR_DOWN = -1
} lift_direction_t;

typedef enum {
    REQ_CAR,
    REQ_HALL_UP,
    REQ_HALL_DOWN
} request_type_t;

/* lifecycle */
void lift_init(void);
void lift_tick_1ms(void);

/* events in */
void lift_request_floor(uint8_t floor, request_type_t t);
void lift_emergency_assert(bool active);

/* state out (for Person 4 / display) */
lift_state_t      lift_get_state(void);
lift_direction_t  lift_get_direction(void);
uint8_t           lift_get_current_floor(void);
uint16_t          lift_get_pending_mask(void);



#endif /* LIFT_LOGIC_H_ */
