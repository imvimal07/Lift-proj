/*
 * Lift_Music.h
 *
 *  Created on: 14 Apr 2026
 *      Author: Gordon Lee
 *
 *   This is a header file to play awkward lift music when operating (Going up or down)
 *
 *
 */

#ifndef LIFT_MUSIC_H_
#define LIFT_MUSIC_H_

#include "DE1SoC_WM8731/DE1SoC_WM8731.h"
#include "HPS_Watchdog/HPS_Watchdog.h"


//Include Floating Point Math Libraries
#include <math.h>


//Defining audio N-bit constants - taken from the lab note and Task 3-1ToneGenerator
#define FSR = 48000 //Fixed Sample Rate (reference clock frequency)
#define M_2PI = 6.2832 //Maximum phase of a radius



#endif /* LIFT_MUSIC_H_ */
