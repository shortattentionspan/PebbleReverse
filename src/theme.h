#pragma once
#include <pebble.h>

// Every color used by the watchface. The default is set in main.c.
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
	GColor icons;
} Theme;
