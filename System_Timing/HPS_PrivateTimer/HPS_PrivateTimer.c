#include "../HPS_PrivateTimer/HPS_PrivateTimer.h"

#include "Util/error.h"
#include <stdlib.h>

signed int HPS_Timer_initialise(HPSTimerCtx_t** pCtx) {

    // Reserve memory for the driver
    HPSTimerCtx_t* ctx = calloc(1, sizeof(HPSTimerCtx_t));
    if (!ctx) return ERR_ALLOCFAIL;

    // Set the timer base address according to Unit 2.1 booklet
    ctx->base = (unsigned int*) 0xFFFEC600;

    /*
       Set the Count Value (Load Register)
Our board has a speed of 200 MB/s.
To make it ring once every 1 millisecond, we set the number to 200,000.
*/
    ctx->base[0] = 200000;

    /*
      Set Control Register (Offset 0x08)
Bit 0 (E): Enable Timer
Bit 1 (A): Auto Restart
Bit 2 (I): Interrupt Enable -> This is very important for the score!
We write the total number 7 (111 in binary).
 */
    ctx->base[2] = 0x7;

    ctx->tick_count = 0;

    *pCtx = ctx;
    return ERR_SUCCESS;
}

// The function that the rest of the group calls to ask for the time
unsigned int HPS_Timer_getTickCount(HPSTimerCtx_t* ctx) {
    if (!ctx) return 0;
    return ctx->tick_count;
}
