#pragma once
#include <pebble.h>

// Every color used by the watchface. The defaults are set in main.c, and the
// user can change them on the settings page (src/pkjs/config.js).
// This is saved on the watch as is, so only add new colors at the end.
typedef struct {
	GColor background;
	GColor numerals;
	GColor major_ticks;
	GColor minor_ticks;
	GColor badge;
	GColor hour_hand;
	GColor minute_hand;
	GColor second_hand;
	GColor hand_outline;
	GColor date_window;
	GColor date_text;
	GColor icons;  // Battery and connected Bluetooth
	GColor bluetooth_lost;
} Theme;
