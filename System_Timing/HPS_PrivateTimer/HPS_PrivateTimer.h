#ifndef HPS_PRIVATETIMER_H_
#define HPS_PRIVATETIMER_H_

#include "Util/driver_ctx.h"

//
typedef struct {
    DrvCtx_t header;
    volatile unsigned int *base; //Timer address (0xFFFEC600)
    unsigned int tick_count;   // Time counter (ms)
} HPSTimerCtx_t;

// For other guys to do here
signed int HPS_Timer_initialise(HPSTimerCtx_t** pCtx);
unsigned int HPS_Timer_getTickCount(HPSTimerCtx_t* ctx);

#endif
