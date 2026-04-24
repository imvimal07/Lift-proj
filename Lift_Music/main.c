/*
 * main.c
 *
 *  Created on: 23 Apr 2026
 *      Author: AORUS
 *
 *  This is the main code to play lift music when it operate (which is configure from the lab 3-1 Tone generator)
 */

#include "Util/watchdog.h"
#include "Util/macros.h"
#include "DE1SoC_Addresses/DE1SoC_Addresses.h"
#include "DE1SoC_WM8731/DE1SoC_WM8731.h"
#include "HPS_GPIO/HPS_GPIO.h"
#include "HPS_I2C/HPS_I2C.h"
#include "FPGA_PIO/FPGA_PIO.h"

#include "Lift_Music.h"


//Include Floating Point Math Libraries
#include <math.h>

//Debugging Function (same as last lab)
#include <stdlib.h>
void exitOnFail(HpsErr_t status){
    if (ERR_IS_ERROR(status)) {
        exit((int)status); //Add breakpoint here to catch failure
    }
}


// -----Main Function-----

int main(void) {
    //Drivers
    WM8731Ctx_t*  audio;
    HPSGPIOCtx_t* gpio;
    HPSI2CCtx_t*  hpsi2c;

    //Initialise Drivers
    exitOnFail(HPS_GPIO_initialise(LSC_BASE_ARM_GPIO, ARM_GPIO_DIR, ARM_GPIO_I2C_GENERAL_MUX, 0, &gpio));
    exitOnFail(HPS_I2C_initialise(LSC_BASE_I2C_GENERAL, I2C_SPEED_STANDARD, &hpsi2c));
    exitOnFail(WM8731_initialise(LSC_BASE_AUDIOCODEC, &hpsi2c->i2c, &audio));

    //Clear both FIFOs
    WM8731_clearFIFO(audio, true,true);

    // Byte index into the PCM buffer
    unsigned int sample_idx = 0;

    while (1) {

        //Always check the FIFO Space before writing to the left/right channel pointers
    	unsigned int space;
    	WM8731_getFIFOSpace(audio, &space);


        //If there is space in the write FIFO for both channels:
        if (space > 0) {

        	signed int audio_sample = (signed int)(signed short)(
        			music_raw[sample_idx] | (music_raw[sample_idx +1] << 8)
		);

        //loop the clip
        	sample_idx += 2;
        	if (sample_idx >= MUSIC_DATA_LEN){
        		sample_idx = 0;
            }

            audio_sample <<= 8;

            // Output tone to left and right channels.
            WM8731_writeSample(audio, audio_sample, audio_sample);
        }
        //Finally reset the watchdog.
        ResetWDT();
    }
}

