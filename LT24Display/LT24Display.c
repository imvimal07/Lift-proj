/*
 * LT24Display.c
 *
 *  Created on: 14 Apr 2026
 *      Author: Gordon Lee
 *
 *      This file is for LT24 to display the state of the lift. Which are Floor number, the mode and the door animation.
 *
 */

//-----Header files-----
#include "Util/watchdog.h"
#include "Util/macros.h"
#include "BasicFont/BasicFont.h"

#include "FPGA_PIO/FPGA_PIO.h"
#include "DE1SoC_Addresses/DE1SoC_Addresses.h"
#include "DE1SoC_LT24/DE1SoC_LT24.h"
#include "HPS_usleep/HPS_usleep.h"

// Include the colour
#include "LCD_Colour.h"

//Debugging Function (same as last lab)
#include <stdlib.h>
void exitOnFail(HpsErr_t status){
    if (ERR_IS_ERROR(status)) {
        exit((int)status); //Add breakpoint here to catch failure
    }
}

//-----Define Peripheral-----
volatile unsigned int  *ledr_ptr   = (volatile unsigned int  *)(0xFF200000U);
volatile unsigned int  *switch_ptr = (volatile unsigned int  *)(0xFF200040U);
volatile unsigned int  *key_ptr    = (volatile unsigned int  *)(0xFF200060U);


//-----Defining areas (In this project, the screen will be portrait and cut in half).-----
//Area1 = Floor Number zone
#define Area1_Y  0
#define Area1_H  120

//Area2 = Direction zone
#define Area2_Y  122
#define Area2_H  60

//Area3 = Door status zone
#define Area3_Y  184
#define Area3_H  60

//Area4 = Emergency zone
#define Area4_Y  246
#define Area4_H  22

//Area5 = Animation zone
#define Area5_Y  268
#define Area5_H  52

//Floor number limits
#define Min_floor 0
#define Max_floor 3

//Lift animation x axis limits
#define Lift_left  20
#define Lift_right 220


//-----Hardware contexts-----
//Variables
FPGAPIOCtx_t* gpio1;
LT24Ctx_t* lt24;


//Change Cache
static int last_floor     = -1;
static int last_mode      = -1;
static int last_door      = -1;
static int last_emergency = -1;
static int last_animation = -1;

//-----Row Buffer------
static unsigned short Row_buf[LT24_WIDTH];

//-----Primitives-----
static void W_R(int y){
	LT24_copyFrameBuffer(lt24, Row_buf, 0, y, LT24_WIDTH, 1);

}

//---Filling the row in the same colour---
//Col = Colour for the entire row
static void R_F(unsigned short Col){
	for (int i = 0; i < LT24_WIDTH; i++) Row_buf[i] = Col;
}

//-----Draw separator-----
static void draw_separator(int y){
	R_F(LT24_WHITE);
	W_R(y);
	W_R(y + 1);
}

//---Display alphabet---
//CI => Character Index
//Ch => Character
//FC => Font Column
// C => Colour for single pixel
//LC => Letter Colour
//BC => background Colour
//px => Pixel x position
//sp => Space position
//ss => Scale step

//--Overlying one scan line of text into the buffer--
static void R_T(const char* text, int x, int font_row,
				int scale, unsigned short LC, unsigned short BC)
{
	for (int CI = 0; text[CI]; CI++){
		unsigned char Ch = (unsigned char)text[CI];
		if (Ch < ' ' || Ch > '~') Ch = ' ';
		for (int FC = 0; FC < 5; FC ++){
			unsigned short C = ((BF_fontMap[Ch-' '][FC] >> font_row) & 1)
								? LC : BC;
			int px = x + CI * 6 * scale + FC * scale;
			for (int ss = 0; ss < scale; ss++)
				if (px + ss >=  0 && px + ss < LT24_WIDTH)
				   Row_buf[px + ss] = C;
		}
		int sp = x + CI * 6 * scale + 5 * scale;
		for (int ss = 0; ss < scale && sp+ss < LT24_WIDTH; ss++)
			 Row_buf[sp + ss] = BC;
	}
}

static int centred_x(const char* text, int scale) {
	int len = 0;
	while (text[len]) len++;
	int x = (LT24_WIDTH - len * 6 * scale)/2;
	return (x < 0) ? 0 : x;
}


//-----Zone rendering-----
//---Zone 1---
static void Render_Z1(int floor, int emergency){
//--Emergency overwrite--
if (emergency){
	for (int y = Area1_Y; y < Area1_Y + Area1_H; y++){
	int ry = y - Area1_Y;
	R_F(LT24_RED);

	//Display "STAY CALM" in scale 2
	if (ry >= 20 && ry < 36)
	R_T("STAY CALM", centred_x("STAY CALM",2),
		(ry - 20) / 2, 2, LT24_YELLOW, LT24_RED);

	//Display "Helps are on" in scale 1
	if (ry >= 50 && ry < 58)
	R_T("Helps are on", centred_x("Helps are on", 2),
		ry - 50, 2, LT24_WHITE, LT24_RED);

	//Display "their way!" in scale 1
	if (ry >= 62 && ry < 70)
	R_T("their way!", centred_x("their way!", 2),
		ry -62, 2, LT24_WHITE, LT24_RED);

	W_R(y);
	}
	draw_separator(Area1_Y + Area1_H);
	return;
}

//--Normal mode--
	char num[2];
	num[0] = '0' + floor;
	num[1] = '\0';

	//Progress bar
	int bar_x  = LT24_WIDTH -12;
	int bar_y  = Area1_Y + 10;
	int bar_h  = Area1_H - 20;
	int filled = (bar_h *(floor - Min_floor)) / (Max_floor - Min_floor);
	int fill_start = bar_y + bar_h - filled;

	for (int y = Area1_Y; y < Area1_Y + Area1_H; y++){
		int ry = y - Area1_Y;
		R_F(LT24_BLACK);

		//Display "FLOOR" in scale 1
		if (ry >= 8 && ry < 16)
			R_T("FLOOR", centred_x("FLOOR",1),
				ry - 8, 1, LCD_LightGrey, LT24_BLACK);

		//Display floor number in scale 5
		if (ry >= 26 && ry < 66)
			R_T(num, centred_x(num, 5),
				(ry - 26) / 5, 5, LCD_LightGrey, LT24_BLACK);

		//Display "FLOOR" in scale 1
		if (ry >= 72 && ry < 80)
			R_T("Floor", centred_x("Floor", 1),
				ry -72, 1, LCD_LightGrey, LT24_BLACK);

		//Progress bar
		if (y >= bar_y && y < bar_y + bar_h){
			Row_buf[bar_x]     = LCD_LightGrey;
			Row_buf[bar_x + 1] = LCD_LightGrey;
			Row_buf[bar_x + 2] = LCD_LightGrey;
		}

		if (y >= fill_start && y < bar_y + bar_h){
			Row_buf[bar_x]     = LCD_LimeGreen;
			Row_buf[bar_x + 1] = LCD_LimeGreen;
			Row_buf[bar_x + 2] = LCD_LimeGreen;
		}

		W_R(y);
	}
	draw_separator(Area1_Y + Area1_H);
}

//---Zone 2---
static void Render_Z2(int mode){
	unsigned short arrow_col;
	const char*    label;

	switch(mode){
	case 1: arrow_col = LT24_GREEN; label = "Going UP"; break;
	case 2: arrow_col = LT24_YELLOW; label = "Going DOWN"; break;
	default: arrow_col = LT24_WHITE; label = "IDLE"; break;
	}

	int arrow_cx   = LT24_WIDTH / 2;
	int arrow_height = 30; //triangle height

	for (int y = Area2_Y; y < Area2_Y + Area2_H; y++){
		int ry = y - Area2_Y;
		R_F(LT24_BLACK);

		if (ry >= 5 && ry < 5 + arrow_height){
			int t = ry - 5;
			int half = - 1;

			if         (mode == 1) half = t;
			else if    (mode == 2) half = arrow_height - t - 1;

			if (half >= 0){
				for (int dx = -half; dx <= half; dx++){
					int px = arrow_cx +dx;
					if (px >= 0 && px < LT24_WIDTH)
						Row_buf[px] = arrow_col;
				}
			}

		}

		if (ry >= 42 && ry < 58)
			R_T(label, centred_x(label, 2),
			    (ry - 42)/ 2, 2, arrow_col, LT24_BLACK);

		W_R(y);
	}
	draw_separator(Area2_Y + Area2_H);
}

//---Zone 3---
static void Render_Z3(int door){
	unsigned short BC = LT24_BLACK;
	unsigned short status_col = door ? LT24_GREEN :LT24_RED;
	const char* line1 = "DOOR";
	const char* line2 = door ? "OPEN" : "CLOSED";
	const char* icon  = door ? "[  ]" : "[--]";

	for (int y = Area3_Y; y < Area3_Y + Area3_H; y++){
			int ry = y - Area3_Y;

			if (ry == 0 || ry==Area3_H -1){
				R_F(LT24_WHITE);
				W_R(y);
				continue;
			}

			R_F(BC);

			//Display "DOOR" label in scale 1
			if (ry >= 8 && ry < 16)
				R_T(line1, centred_x(line1, 2),
					ry - 8, 1, LT24_WHITE, BC);

			//Display door states "OPEN/CLOSE" in scale 2
			if (ry >= 22 && ry < 38)
				R_T(line2, centred_x(line2, 2),
					(ry - 22) / 2, 2, status_col, BC);

			//Display icon in scale 1
			if (ry >= 44 && ry < 52)
				R_T(icon, centred_x(icon, 1),
					ry - 44, 1, status_col, BC);

			W_R(y);
	}
	draw_separator(Area3_Y + Area3_H);

}

//---Zone 4---
static void Render_Z4(int emergency){
	unsigned short BC = emergency ? LT24_RED : LT24_BLACK;
	unsigned short LC = emergency ? LT24_YELLOW : LT24_BLACK;
	const char* text  = emergency ? "!! EMERGENCY - LIFT STOPPED!!" : "";

	for (int y = Area4_Y; y < Area4_Y + Area4_H; y++){
		int ry = y - Area4_Y;
		R_F(BC);

		//Display Emergency text in scale 1
		if (ry >= 7 && ry < 15 && emergency)
			R_T(text, 2, ry - 7, 1, LC, BC);

		W_R(y);
	}
}

//---Zone 5---
static void Draw_Door_Frame (int panel_w){
	int inner_left  = Lift_left   + 1;
	int inner_right = Lift_right  - 1;
	int inner_width = inner_right - inner_left;
	int max_w       = inner_width / 2;

	if (panel_w < 0)     panel_w = 0;
	if (panel_w > max_w) panel_w = max_w;

	//left panel head left, right panel head right
	int lp_start = inner_left;
	int lp_end   = inner_left  + panel_w;
	int rp_start = inner_right - panel_w;
	int rp_end   = inner_right;

	for (int y = Area5_Y; y < Area5_Y + Area5_H; y++){
		int ry = y - Area5_Y;
		R_F(LT24_BLACK);

		if (ry == 0 || ry == Area5_H -1){
			for (int x = Lift_left; x <= Lift_right; x++) Row_buf[x] = LT24_WHITE;
			W_R(y);
			continue;
		}
		Row_buf[Lift_left]  = LT24_WHITE;
		Row_buf[Lift_right] = LT24_WHITE;

		for (int x = lp_start; x < lp_end; x++) Row_buf[x] = LCD_IronGrey;
		for (int x = rp_start; x < rp_end; x++) Row_buf[x] = LCD_IronGrey;

		W_R(y);
		ResetWDT();
	}
}


static void Render_Z5(int door){
	int inner_width  = (Lift_right -1) - (Lift_left +1);
	int max_w    = inner_width / 2;
	Draw_Door_Frame(door ? 0 : max_w);
}

static void Animate_Door(int from_door, int to_door){
	int inner_width = (Lift_right - 1) - (Lift_left + 1);
	int max_w       = inner_width / 2;

	int start_w = from_door ? 0: max_w;
	int end_w = to_door ? 0: max_w;

	const int frames = 16;

    //Each panel covers half of the inner width when closed
    for (int f = 1; f <= frames; f++){
    	int w = start_w + (end_w - start_w) *  f / frames;
    	Draw_Door_Frame(w);
    	ResetWDT();
    	usleep(15000);
    }

    Draw_Door_Frame(end_w);
}


//-----Initiate LCD-----
static void LCD_init(void){
	FPGA_PIO_initialise(LSC_BASE_GPIO_JP1, LSC_CONFIG_GPIO, &gpio1);
	LT24_initialise(&gpio1->gpio, LSC_BASE_LT24HWDATA, &lt24);
	LT24_clearDisplay(lt24, LT24_BLACK);
	ResetWDT();
}

//-----LCD Update-----
void lcd_update(int floor, int mode, int door, int emergency){
	if(!LT24_isInitialised(lt24)) return;

	int fc = (floor        != last_floor);
	int mc = (mode         != last_mode);
	int dc = (door         != last_door);
	int ec = (emergency    != last_emergency);
	int ac = (door         != last_animation);

	if(ec){
		Render_Z1(floor, emergency);
		Render_Z2(mode);
		Render_Z3(door);
		Render_Z4(emergency);
		Render_Z5(door);
	}else{
		if (fc || mc) Render_Z1(floor, emergency);
		if (mc)       Render_Z2(mode);
		if (dc)       Render_Z3(door);
		if (ec)       Render_Z4(emergency);
		if (ac){;
			if (last_door < 0) Render_Z5(door);
			else
				Animate_Door(last_door, door);
		}
	}
	last_floor     = floor;
	last_mode      = mode;
	last_door      = door;
	last_emergency = emergency;
	last_animation = door;
}

//----Main function----
int main(void) {
	LCD_init();

	// Initial state, floor 1, idle, door closed, no emergency
	lcd_update(0, 0, 0, 0);

	int current_floor = 0;
	int prev_keys      = 0xF;

	while (1){
		ResetWDT();

		unsigned int keys = *key_ptr & 0xF;
		unsigned int pressed = (~keys) & prev_keys & 0xF;

		//Floor selection
		if (pressed & 0x1) current_floor = 0;
		if (pressed & 0x2) current_floor = 1;
		if (pressed & 0x4) current_floor = 2;
		if (pressed & 0x8) current_floor = 3;

		unsigned int sw_val = *switch_ptr   & 0x3FF;
		int          mode   = (sw_val >>4)  & 0x3;
		int          door   = (sw_val >>6)  & 0x1;
		int          emergency = (sw_val >>9) & 0x1;

		*ledr_ptr = (1 << current_floor);

		lcd_update (current_floor, mode, door, emergency);

		prev_keys = keys;

	}
}


