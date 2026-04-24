/*
 * door_logic.h
 *
 *  Created on: Apr 16, 2026
 *      Author: vimal
 */

#ifndef DOOR_LOGIC_H_
#define DOOR_LOGIC_H_

#include <stdbool.h>

typedef enum {
    DOOR_CLOSED,
    DOOR_OPENING,
    DOOR_OPEN,
    DOOR_CLOSING
} door_state_t;

void door_init(void);
void door_tick_1ms(void);

/* called by lift FSM */
void door_open_request(void);

/* called by passenger button presses (via Person 3) */
void door_hold_request(void);
void door_force_close_request(void);

bool          door_is_closed(void);
bool          door_cycle_complete(void);
door_state_t  door_get_state(void);



#endif /* DOOR_LOGIC_H_ */
