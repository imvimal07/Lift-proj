/*
 * 7SegmentState.c
 *
 *  Created on: 12 Apr 2026
 *      Author: Gordon Lee
 *
 *      This is a file to showcasing the user interface mode when idle, door open/close and emergency mode
 */


//include drivers
#include "Util/watchdog.h"
#include "DE1SoC_Addresses/DE1SoC_Addresses.h"


//Defining peripheral
volatile unsigned int  *key_ptr    = (unsigned int  *)LSC_BASE_KEYS;
volatile unsigned int  *ledr_ptr   = (unsigned int  *)LSC_BASE_RED_LEDS;
volatile unsigned int  *switch_ptr = (unsigned int  *)LSC_BASE_SLIDE_SWITCH;
volatile unsigned char *sevenseg03_ptr = (unsigned char *) 0xFF200020;
volatile unsigned char *sevenseg45_ptr = (unsigned char *) 0xFF200030; // HEX4-HEX5


//Defining numbers
static const unsigned char seg7[10] = {
    0x3F, // 0
    0x06, // 1
    0x5B, // 2
    0x4F, // 3
    0x66, // 4
    0x6D, // 5
    0x7D, // 6
    0x07, // 7
    0x7F, // 8
    0x6F  // 9
};

//Defining alphabets
static const unsigned char seg7_I = 0x06; // I
static const unsigned char seg7_d = 0x5E; // d
static const unsigned char seg7_H = 0x76; // H
static const unsigned char seg7_E = 0x79; // E
static const unsigned char seg7_L = 0x38; // L
static const unsigned char seg7_P = 0x73; // P
static const unsigned char seg7_O = 0x3F; // O
static const unsigned char seg7_N = 0x37; // N
static const unsigned char seg7_r = 0x50; // r
static const unsigned char seg7_C = 0x39; // C

//main code
int main(void) {

	//Red LED blinder during emergency mode
	int blink_counter = 0;
	int blink_state   = 0;      // 0 = off, 1 = on
	int blink_speed   = 15000;  // ms

    while (1) {
        unsigned int sw_val = *switch_ptr & 0x3FF;
        *ledr_ptr = sw_val;

        if (sw_val == 0) {
            // No switches active — display "IDLE" across HEX3, HEX2, HEX1, HEX0
        	*(sevenseg45_ptr + 1) = 0;      // HEX5
        	*(sevenseg45_ptr + 0) = 0;      // HEX4
            *(sevenseg03_ptr + 3) = seg7_I; // HEX3
            *(sevenseg03_ptr + 2) = seg7_d; // HEX2
            *(sevenseg03_ptr + 1) = seg7_L; // HEX1
            *(sevenseg03_ptr + 0) = seg7_E; // HEX0

            *ledr_ptr = 0;

        } else if (sw_val & (1 << 9)) {
        	// Emergency  mode (SW9 is on)
        	blink_counter++;
        	if (blink_counter >= blink_speed){
        		blink_counter = 0;
        		blink_state = !blink_state; //toggle on/off
        	}
        	if (blink_state)
        		 *ledr_ptr = 0x3FF;
        	else
        		 *ledr_ptr = 0x000;

            // Display "HELP" as emergency contact function
        	*(sevenseg45_ptr + 1) = 0;      // HEX5
        	*(sevenseg45_ptr + 0) = 0;      // HEX4
        	*(sevenseg03_ptr + 3) = seg7_H; // HEX3
        	*(sevenseg03_ptr + 2) = seg7_E; // HEX2
        	*(sevenseg03_ptr + 1) = seg7_L; // HEX1
        	*(sevenseg03_ptr + 0) = seg7_P; // HEX0

        } else if (sw_val & (1 << 8)) {
        	// Switches 8 on - display "drOPEN" as door open function
        	*(sevenseg45_ptr + 1) = seg7_d; // HEX5
        	*(sevenseg45_ptr + 0) = seg7_r; // HEX4
        	*(sevenseg03_ptr + 3) = seg7_O; // HEX3
        	*(sevenseg03_ptr + 2) = seg7_P; // HEX2
        	*(sevenseg03_ptr + 1) = seg7_E; // HEX1
        	*(sevenseg03_ptr + 0) = seg7_N; // HEX0

        } else if (sw_val & (1 << 7)) {
        	// Switches 7 on - display "drCLSE" as door close function
        	*(sevenseg45_ptr + 1) = seg7_d; // HEX5
        	*(sevenseg45_ptr + 0) = seg7_r; // HEX4
        	*(sevenseg03_ptr + 3) = seg7_C; // HEX3
        	*(sevenseg03_ptr + 2) = seg7_L; // HEX2
        	*(sevenseg03_ptr + 1) = 0x6D;   // HEX1
        	*(sevenseg03_ptr + 0) = seg7_E; // HEX0

        } else {

        	blink_counter = 0;
        	blink_state   = 0;

        }

        HPS_ResetWatchdog();
    }
}

