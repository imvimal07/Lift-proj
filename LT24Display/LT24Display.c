/*
 * LT24Display.c
 *
 *  Created on: 14 Apr 2026
 *      Author: Gordon Lee
 *
 *      This file is for LT24 to display the state of the lift. Which are Floor number, the mode
 *
 */

//-----Header files-----
#include "Util/watchdog.h"
#include "Util/macros.h"

#include "BasicFont/BasicFont.h"

#include "FPGA_PIO/FPGA_PIO.h"
#include "DE1SoC_Addresses/DE1SoC_Addresses.h"
#include "DE1SoC_LT24/DE1SoC_LT24.h"

// Include the colour
#include "LCD_Colour.h"

//-----Define Peripheral-----
volatile unsigned int  *ledr_ptr   = (unsigned int  *)LSC_BASE_RED_LEDS;
volatile unsigned int  *switch_ptr = (unsigned int  *)LSC_BASE_SLIDE_SWITCH;

//-----Defining areas (In this project, the screen will be portrait and cut in half).-----
//Area 1 is the top, for displaying the states (Door, floor and mode)


//Area 2 is the bottom, for displaying the door animation




//----main function----
int main(void) {
 while(1){
	 unsigned int sw_val = *switch_ptr & 0x3FF;
	 *ledr_ptr = sw_val;

	 if (sw_val == 0) {

	 }
 }
}


