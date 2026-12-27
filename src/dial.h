#pragma once
#include <pebble.h>
#include "theme.h"

// Draws the background, minute track, numerals and (optionally) the "pebble" badge.
// The 9 is left out when the date window takes its place.
void dial_draw(GContext *ctx, GRect bounds, const Theme *theme, bool show_badge, bool show_nine);
