/*
 * Lift_Awkward_Music.C
 *
 *  Created on: 13 Apr 2026
 *      Author: Gordon Lee
 *
 *      This file is to play awkward lift music when operating (Going up or down)
 */


#include "Lift_Music.h"
#include "DE1SoC_Addresses/DE1SoC_Addresses.h"



// Audio code base address on DE1-SoC
#define AUDIO_BASE 0xFF203040

int main(void) {
    // Initialise audio code
    WM8731_init(AUDIO_BASE);

    while (1) {
        // Write left and right channel samples
        WM8731_writeSample(AUDIO_BASE, leftSample, rightSample);

        HPS_ResetWatchdog();
    }
}
