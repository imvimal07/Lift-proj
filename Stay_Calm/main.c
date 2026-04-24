/*
 * main.c
 *
 *Created on: 23 Apr 2026
 *      Author: AORUS
 *
 *  This is the main code to play stay calm sound effect when it operate (which is configure from the lab 3-1 Tone generator)
 */

#include "Util/watchdog.h"
#include "Util/macros.h"
#include "DE1SoC_Addresses/DE1SoC_Addresses.h"
#include "DE1SoC_WM8731/DE1SoC_WM8731.h"
#include "HPS_GPIO/HPS_GPIO.h"
#include "HPS_I2C/HPS_I2C.h"
#include "Stay_Calm.h"

#include <stdlib.h>

static void exitOnFail(HpsErr_t status) {
    if (ERR_IS_ERROR(status)) {
        exit((int)status);
    }
}

int main(void) {

    /* Drivers */
    WM8731Ctx_t*  audio;
    HPSGPIOCtx_t* gpio;
    HPSI2CCtx_t*  hpsi2c;

    /* Initialise drivers: HPS GPIO (sets I2C mux), I2C, then WM8731 codec. */
    exitOnFail(HPS_GPIO_initialise(LSC_BASE_ARM_GPIO,
                                    ARM_GPIO_DIR,
                                    ARM_GPIO_I2C_GENERAL_MUX,
                                    0, &gpio));

    exitOnFail(HPS_I2C_initialise(LSC_BASE_I2C_GENERAL,
                                   I2C_SPEED_STANDARD,
                                   &hpsi2c));

    exitOnFail(WM8731_initialise(LSC_BASE_AUDIOCODEC,
                                  &hpsi2c->i2c,
                                  &audio));

    /* Flush both sides of the audio FIFO. */
    WM8731_clearFIFO(audio, true, true);

    /* Byte index into the embedded PCM buffer. */
    unsigned int sample_idx = 0;

    /* Main loop: feed samples whenever the FIFO has room. */
    while (1) {

        unsigned int space;
        WM8731_getFIFOSpace(audio, &space);

        if (space > 0) {

            /* Reassemble one 16-bit little-endian signed sample. */
            signed int sample = (signed int)(signed short)(
                music_raw[sample_idx] |
                (music_raw[sample_idx + 1] << 8)
            );

            sample_idx += 2;
            if (sample_idx >= MUSIC_DATA_LEN) {
                sample_idx = 0;   /* loop the clip */
            }

            /* The audio FIFO takes 24-bit signed samples in the low
             * 24 bits of a 32-bit word. Promote 16-bit -> 24-bit. */
            sample <<= 8;

            /* Mono source -> duplicate to left and right. */
            WM8731_writeSample(audio, sample, sample);
        }

        ResetWDT();
    }
}
