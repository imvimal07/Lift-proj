#include "HPS_PrivateTimer/HPS_PrivateTimer.h"
#include "Util/watchdog.h"

int main(void) {
    // Create a pointer to the timer driver
    HPSTimerCtx_t* timer = NULL;

    // Start the timer (the same function wrote in the .c file)
    HPS_Timer_initialise(&timer);

    while(1) {
        // Reset the watchdog
        ResetWDT();

        // We're not doing anything special right now, we just want it to compile
        }

    return 0;
}
