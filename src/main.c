#include "pebble.h"
#include "dial.h"
#include "theme.h"

#define PERSIST_KEY_THEME 1
#define PERSIST_KEY_SECOND_HAND_ALWAYS 2
#define PERSIST_KEY_SECOND_HAND_SECONDS 3

// Default colors, used until the user changes them on the phone. On black & white watches everything has to be GColorBlack or GColorWhite.
static Theme theme;
static void load_default_theme() {
	theme = (Theme) {
		.background = GColorWhite,
		.numerals = GColorBlack,
		.major_ticks = GColorBlack,
		.minor_ticks = GColorBlack,
		.badge = GColorBlack,
		.hour_hand = GColorBlack,
		.minute_hand = GColorBlack,
		.second_hand = PBL_IF_COLOR_ELSE(GColorRed, GColorBlack),
		.hand_outline = GColorWhite,
		.date_window = GColorBlack,
		.date_text = GColorWhite,
		.icons = GColorBlack,
		.bluetooth_lost = PBL_IF_COLOR_ELSE(GColorRed, GColorBlack),
	};
}

// Layout. Pebble Time 2 (emery) is 200x228, all other supported watches are 144x168.
// Images are picked per platform by the SDK ("~emery" files, see tools/make_emery_images.py).
#ifdef PBL_PLATFORM_EMERY
// The date window takes the place of the 9, inside the minute track
#define DATE_WINDOW_RIGHT_MARGIN 9
#define BATTERY_FRAME GRect(71, 6, 58, 36)
#define BLUETOOTH_FRAME GRect(82, 186, 36, 36)
#define CENTER_DOT_RADIUS 3
#define SECOND_HAND_LENGTH 96
#define SECOND_HAND_TAIL 22
#define SECOND_HAND_WIDTH 3
#else
#define DATE_WINDOW_RIGHT_MARGIN 0
#define BATTERY_FRAME GRect(53, 4, 41, 24)
#define BLUETOOTH_FRAME GRect(60, 139, 24, 24)
#define CENTER_DOT_RADIUS 2
#define SECOND_HAND_LENGTH 70
#define SECOND_HAND_TAIL 16
#define SECOND_HAND_WIDTH 1
#endif
// Date window, the same size in pixels on every watch
#define DATE_WINDOW_SIZE GSize(27, 21)
#define DATE_FONT_SIZE 21
#define DATE_DIGIT_HEIGHT 15
// How long the second hand stays visible after a shake, in seconds (must match src/pkjs/config.js)
#define SECOND_HAND_SECONDS_DEFAULT 35
#define SECOND_HAND_SECONDS_MAX 40

// Window
static Window *window;
static Layer *window_layer;
static GRect window_bounds;
// Background
static Layer *dial_layer;
// Time
static struct tm *current_time;
// Hands
static Layer *hands_layer;
static GPath *minute_hand;
static GPath *hour_hand;
// Half width, length from the center to the tip, and tail length. The end narrows over a stretch as long as the hand is wide
// to a blunt tip 3 pixels wide (the outline covers the outermost pixels).
#define TIP_HALF_WIDTH 2
#define HAND_POINTS(half, length, tail) { 6, (GPoint[]) { \
	{ -(half), tail }, { half, tail }, { half, -(length) + 2 * (half) }, \
	{ TIP_HALF_WIDTH, -(length) }, { -TIP_HALF_WIDTH, -(length) }, { -(half), -(length) + 2 * (half) } } }
#ifdef PBL_PLATFORM_EMERY
const GPathInfo MINUTE_HAND_POINTS = HAND_POINTS(5, 94, 16);
const GPathInfo HOUR_HAND_POINTS = HAND_POINTS(6, 58, 16);
#else
const GPathInfo MINUTE_HAND_POINTS = HAND_POINTS(4, 69, 12);
const GPathInfo HOUR_HAND_POINTS = HAND_POINTS(5, 43, 12);
#endif
static bool second_hand_showing = false;
// Second hand settings, changed on the phone. 0 seconds means a shake doesn't show it.
static bool second_hand_always = false;
static int second_hand_seconds = SECOND_HAND_SECONDS_DEFAULT;
// Date Window
static GRect date_frame;
// Date Text
static TextLayer *date_layer;
static char date_text[] = "13";
//static TextLayer *event_layer;
//static TextLayer *event_layer_loc;
// Status
static bool status_showing = false;
// Bluetooth
static BitmapLayer *bt_layer;
static GBitmap *icon_bt_connected;
static GBitmap *icon_bt_disconnected;
static bool bt_status = false;
static bool already_vibrated = false;
// Pebble Battery Icon
static BitmapLayer *battery_layer;
static GBitmap *icon_battery_charging;
static GBitmap *icon_battery_100;
static GBitmap *icon_battery_90;
static GBitmap *icon_battery_80;
static GBitmap *icon_battery_70;
static GBitmap *icon_battery_60;
static GBitmap *icon_battery_50;
static GBitmap *icon_battery_40;
static GBitmap *icon_battery_30;
static GBitmap *icon_battery_20;
static GBitmap *icon_battery_10;
static uint8_t battery_level;
static bool battery_plugged = false;
static bool battery_charging = false;
static bool battery_hide = false;
// Timers
static AppTimer *display_timer;
static AppTimer *vibrate_timer;
static AppTimer *second_hand_timer;

///
/// Easy set items for version management (and future settings screen)
///
static bool badge = true;
static bool hide_date = false;

///
/// Draw Callbacks
///
// Draw/Update/Hide Battery icon. Loads appropriate icon per battery state. Sets appropriate hide/unhide status for state. Activates hide status. -- DONE
void draw_battery_icon() {
	if (battery_plugged && !status_showing) {
		if (battery_charging) bitmap_layer_set_bitmap(battery_layer, icon_battery_charging);
		else bitmap_layer_set_bitmap(battery_layer, icon_battery_100);
	}
	else {
		// Newer watches report the exact percentage, so round to the nearest icon
		const int icon_level = (battery_level + 5) / 10 * 10;
		if (icon_level == 100) bitmap_layer_set_bitmap(battery_layer, icon_battery_100);
		else if (icon_level == 90) bitmap_layer_set_bitmap(battery_layer, icon_battery_90);
		else if (icon_level == 80) bitmap_layer_set_bitmap(battery_layer, icon_battery_80);
		else if (icon_level == 70) bitmap_layer_set_bitmap(battery_layer, icon_battery_70);
		else if (icon_level == 60) bitmap_layer_set_bitmap(battery_layer, icon_battery_60);
		else if (icon_level == 50) bitmap_layer_set_bitmap(battery_layer, icon_battery_50);
		else if (icon_level == 40) bitmap_layer_set_bitmap(battery_layer, icon_battery_40);
		else if (icon_level == 30) bitmap_layer_set_bitmap(battery_layer, icon_battery_30);
		else if (icon_level == 20) bitmap_layer_set_bitmap(battery_layer, icon_battery_20);
		else bitmap_layer_set_bitmap(battery_layer, icon_battery_10);
	}
	if (battery_plugged) battery_hide = false;
	else if (battery_level <= 30) battery_hide = false;
	else if (status_showing) battery_hide = false;
	else battery_hide = true;
	layer_set_hidden(bitmap_layer_get_layer(battery_layer), battery_hide);
}
// Draw/Update/Hide bluetooth status icon. Loads appropriate icon. Sets appropriate hide/unhide status per status. ("draw_bt_icon" is separate from "bt_connection_handler" as to not vibrate if not connected on init)
void draw_bt_icon() {
	if (bt_status) bitmap_layer_set_bitmap(bt_layer, icon_bt_connected);
	else bitmap_layer_set_bitmap(bt_layer, icon_bt_disconnected);
	if (status_showing) layer_set_hidden(bitmap_layer_get_layer(bt_layer), false);
	else layer_set_hidden(bitmap_layer_get_layer(bt_layer), bt_status);
}
// Draw/Update Date
void draw_date() {
	strftime(date_text, sizeof(date_text), "%d", current_time);
	text_layer_set_text(date_layer, date_text);
}
// Draw the dial and the date window
void draw_dial(Layer *layer, GContext *ctx) {
	const bool show_date = !hide_date || status_showing;
	dial_draw(ctx, layer_get_bounds(layer), &theme, badge, !show_date);
	if (show_date) {
		graphics_context_set_fill_color(ctx, theme.date_window);
		graphics_fill_rect(ctx, date_frame, 0, GCornerNone);
		graphics_context_set_stroke_color(ctx, theme.date_text);
		graphics_context_set_stroke_width(ctx, 1);
		graphics_draw_rect(ctx, grect_crop(date_frame, 1));
	}
}
// Point at the given distance from the center, for a counterclockwise dial
static GPoint second_hand_point(GPoint center, int seconds, int distance) {
	const int32_t angle = -(TRIG_MAX_ANGLE * seconds / 60);
	return GPoint(center.x + sin_lookup(angle) * distance / TRIG_MAX_RATIO,
	              center.y - cos_lookup(angle) * distance / TRIG_MAX_RATIO);
}
// Draw/Update Clock Hands
void draw_hands(Layer *layer, GContext *ctx){
  (void) layer;
  time_t now = time(NULL);
	struct tm *t = localtime(&now);
	// Hour hand
	graphics_context_set_fill_color(ctx, theme.hour_hand);
	graphics_context_set_stroke_color(ctx, theme.hand_outline);
	gpath_rotate_to(hour_hand, /*TRIG_MAX_ANGLE*/ -( (((TRIG_MAX_ANGLE * t->tm_hour) / 12) + (((TRIG_MAX_ANGLE * t->tm_min) / 60) / 12)))); //Moves hour hand 1/60th between hour indicators.  Only updates per minute.
	gpath_draw_filled(ctx, hour_hand);
	gpath_draw_outline(ctx, hour_hand);
	// Minute hand
	gpath_rotate_to(minute_hand, /*TRIG_MAX_ANGLE*/ - (TRIG_MAX_ANGLE * t->tm_min / 60));
	graphics_context_set_fill_color(ctx, theme.minute_hand);
	gpath_draw_filled(ctx, minute_hand);
	gpath_draw_outline(ctx, minute_hand);
	const GPoint center = grect_center_point(&window_bounds);
	// Second hand (red, or black on black & white watches)
	if (second_hand_showing) {
		graphics_context_set_stroke_color(ctx, theme.second_hand);
		graphics_context_set_stroke_width(ctx, SECOND_HAND_WIDTH);
		graphics_draw_line(ctx, second_hand_point(center, t->tm_sec, -SECOND_HAND_TAIL), second_hand_point(center, t->tm_sec, SECOND_HAND_LENGTH));
	}
	// Dot in the middle
	graphics_context_set_fill_color(ctx, theme.hand_outline);
	graphics_fill_circle(ctx, center, CENTER_DOT_RADIUS);
	graphics_context_set_fill_color(ctx, theme.minute_hand);
	graphics_fill_circle(ctx, center, CENTER_DOT_RADIUS - 1);	
}
// Hides status icons. Call draw of default battery/bluetooth icons (which will show or hide icon based on set logic). Hides date/window if selected
void hide_status() {
	status_showing = false;
	draw_battery_icon();
	draw_bt_icon();
	layer_set_hidden(text_layer_get_layer(date_layer), hide_date);
	layer_mark_dirty(dial_layer);
}
// Shows status icons. Call draw of default battery/bluetooth icons (which will show or hide icon based on set logic). Shows date/window.
void show_status() {
	status_showing = true;
	// Redraws battery icon
	draw_battery_icon();
	// Shows current bluetooth status icon
	draw_bt_icon();
	// Show Date Window & Date
	layer_set_hidden(text_layer_get_layer(date_layer), false);
	layer_mark_dirty(dial_layer);
	// 4 Sec timer then call "hide_status". Cancels previous timer if another show_status is called within the 4000ms
	app_timer_cancel(display_timer);
	display_timer = app_timer_register(4000, hide_status, NULL);
}
///
/// PEBBLE HANDLERS
///
// Battery state handler. Updates battery level, plugged, charging states. Calls "draw_battery_icon".
void battery_state_handler(BatteryChargeState c) {
	battery_level = c.charge_percent;
	battery_plugged = c.is_plugged;
	battery_charging = c.is_charging;
	draw_battery_icon();
}
void short_pulse(){
	vibes_short_pulse();
}
// If bluetooth is still not connected after 5 sec delay, vibrate. (double vibe was too easily confused with a signle short vibe.  Two short vibes was easier to distinguish from a notification)
void bt_vibrate(){
	if (!bt_status && !already_vibrated) {
		already_vibrated = true;
		app_timer_register(0, short_pulse, NULL);
		app_timer_register(350, short_pulse, NULL);
	}
}
// Bluetooth connection status handler.  Updates bluetooth status. Calls "draw_bt_icon". If bluetooth not connected, wait 5 seconds then call "bt_vibrate". Cancel any vibrate timer if status change in 5 seconds (minimizes repeat vibration alerts)
void bt_connection_handler(bool bt) {
	bt_status = bt;
	draw_bt_icon();
	app_timer_cancel(vibrate_timer);
	if (!bt_status) vibrate_timer = app_timer_register(5000, bt_vibrate, NULL);
	else if (bt_status && already_vibrated) already_vibrated = false;
}
// Time Update Handler. Set current time, redraw date (to update when changed not at 2359) and update hands layer
void update_time(struct tm *t, TimeUnits units_changed) {
	current_time = t;
	layer_mark_dirty(hands_layer);
	draw_date();
}
// Shows or hides the second hand. The watch only updates every second while it is showing, to save battery.
static void set_second_hand(bool show) {
	second_hand_showing = show;
	tick_timer_service_subscribe(show ? SECOND_UNIT : MINUTE_UNIT, update_time);
	layer_mark_dirty(hands_layer);
}
static void cancel_second_hand_timer() {
	if (second_hand_timer) app_timer_cancel(second_hand_timer);
	second_hand_timer = NULL;
}
static void second_hand_timeout(void *data) {
	second_hand_timer = NULL;
	set_second_hand(false);
}
// Shows the second hand for the time set by the user. Shaking again restarts the timer.
static void show_second_hand_for_a_while() {
	if (second_hand_always || second_hand_seconds == 0) return;
	cancel_second_hand_timer();
	second_hand_timer = app_timer_register(second_hand_seconds * 1000, second_hand_timeout, NULL);
	if (!second_hand_showing) set_second_hand(true);
}
// Puts the second hand in its normal state, when no shake is active
static void reset_second_hand() {
	cancel_second_hand_timer();
	set_second_hand(second_hand_always);
}
// Shake/Tap Handler. On shake/tap... show the status icons and the second hand
void tap_handler(AccelAxisType axis, int32_t direction) {
	show_status();
	show_second_hand_for_a_while();
}
// Loads a black on white status icon in the given color, on the theme's background
static GBitmap *load_icon(GColor color, uint32_t resource_id) {
	GBitmap *icon = gbitmap_create_with_resource(resource_id);
#ifdef PBL_COLOR
	int num_colors = 0;
	switch (gbitmap_get_format(icon)) {
		case GBitmapFormat1BitPalette: num_colors = 2; break;
		case GBitmapFormat2BitPalette: num_colors = 4; break;
		case GBitmapFormat4BitPalette: num_colors = 16; break;
		default: break;
	}
	GColor *palette = gbitmap_get_palette(icon);
	for (int i = 0; palette && i < num_colors; i++) {
		// 0 is black (icon) and 3 is white (background). Greys in between smooth the edges.
		const int white = palette[i].r, black = 3 - white;
		palette[i].r = (color.r * black + theme.background.r * white + 1) / 3;
		palette[i].g = (color.g * black + theme.background.g * white + 1) / 3;
		palette[i].b = (color.b * black + theme.background.b * white + 1) / 3;
	}
#else
	// Black & white icons have no palette, so flip every pixel to get white on black
	if (gcolor_equal(color, GColorWhite)) {
		uint8_t *data = gbitmap_get_data(icon);
		const int size = gbitmap_get_bytes_per_row(icon) * gbitmap_get_bounds(icon).size.h;
		for (int i = 0; i < size; i++) data[i] = ~data[i];
	}
#endif
	return icon;
}
static void load_icons() {
	icon_bt_connected = load_icon(theme.icons, RESOURCE_ID_BLUETOOTH_CONNECTED);
	icon_bt_disconnected = load_icon(theme.bluetooth_lost, RESOURCE_ID_BLUETOOTH_DISCONNECTED);
	icon_battery_charging = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_CHARGING);
	icon_battery_100 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_100);
	icon_battery_90 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_90);
	icon_battery_80 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_80);
	icon_battery_70 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_70);
	icon_battery_60 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_60);
	icon_battery_50 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_50);
	icon_battery_40 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_40);
	icon_battery_30 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_30);
	icon_battery_20 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_20);
	icon_battery_10 = load_icon(theme.icons, RESOURCE_ID_ICON_BATTERY_10);
}
static void unload_icons() {
	gbitmap_destroy(icon_battery_charging);
	gbitmap_destroy(icon_battery_100);
	gbitmap_destroy(icon_battery_90);
	gbitmap_destroy(icon_battery_80);
	gbitmap_destroy(icon_battery_70);
	gbitmap_destroy(icon_battery_60);
	gbitmap_destroy(icon_battery_50);
	gbitmap_destroy(icon_battery_40);
	gbitmap_destroy(icon_battery_30);
	gbitmap_destroy(icon_battery_20);
	gbitmap_destroy(icon_battery_10);
	gbitmap_destroy(icon_bt_connected);
	gbitmap_destroy(icon_bt_disconnected);
}
///
/// Settings
///
// Reads the saved settings. Anything that isn't saved keeps its default.
static void load_settings() {
	load_default_theme();
	if (persist_exists(PERSIST_KEY_THEME)) persist_read_data(PERSIST_KEY_THEME, &theme, sizeof(theme));
	if (persist_exists(PERSIST_KEY_SECOND_HAND_ALWAYS)) second_hand_always = persist_read_bool(PERSIST_KEY_SECOND_HAND_ALWAYS);
	if (persist_exists(PERSIST_KEY_SECOND_HAND_SECONDS)) second_hand_seconds = persist_read_int(PERSIST_KEY_SECOND_HAND_SECONDS);
}
// Colors that are set on layers instead of being used while drawing
static void apply_layer_colors() {
	bitmap_layer_set_background_color(battery_layer, theme.background);
	text_layer_set_text_color(date_layer, theme.date_text);
}
// Redraws everything in the current colors
static void apply_theme() {
	// The icons are recolored when they are loaded
	unload_icons();
	load_icons();
	draw_battery_icon();
	draw_bt_icon();
	apply_layer_colors();
	layer_mark_dirty(window_layer);
}
static GColor color_from_hex(int32_t hex) {
#ifdef PBL_COLOR
	return GColorFromHEX(hex);
#else
	// Black & white: pick whichever is closer in brightness
	const int brightness = (((hex >> 16) & 0xFF) * 3 + ((hex >> 8) & 0xFF) * 6 + (hex & 0xFF)) / 10;
	return brightness >= 128 ? GColorWhite : GColorBlack;
#endif
}
static void receive_second_hand_settings(DictionaryIterator *iter) {
	const Tuple *always = dict_find(iter, MESSAGE_KEY_SecondHandAlways);
	const Tuple *seconds = dict_find(iter, MESSAGE_KEY_SecondHandSeconds);
	if (always) {
		second_hand_always = always->value->int32 != 0;
		persist_write_bool(PERSIST_KEY_SECOND_HAND_ALWAYS, second_hand_always);
	}
	if (seconds) {
		const int value = seconds->value->int32;
		second_hand_seconds = value < 0 ? 0 : value > SECOND_HAND_SECONDS_MAX ? SECOND_HAND_SECONDS_MAX : value;
		persist_write_int(PERSIST_KEY_SECOND_HAND_SECONDS, second_hand_seconds);
	}
	if (always || seconds) reset_second_hand();
}
// Settings received from the phone
static void inbox_received(DictionaryIterator *iter, void *context) {
	receive_second_hand_settings(iter);
	const struct {
		uint32_t key;
		GColor *color;
	} settings[] = {
		{ MESSAGE_KEY_BackgroundColor, &theme.background },
		{ MESSAGE_KEY_NumeralsColor, &theme.numerals },
		{ MESSAGE_KEY_MajorTicksColor, &theme.major_ticks },
		{ MESSAGE_KEY_MinorTicksColor, &theme.minor_ticks },
		{ MESSAGE_KEY_BadgeColor, &theme.badge },
		{ MESSAGE_KEY_HourHandColor, &theme.hour_hand },
		{ MESSAGE_KEY_MinuteHandColor, &theme.minute_hand },
		{ MESSAGE_KEY_SecondHandColor, &theme.second_hand },
		{ MESSAGE_KEY_HandOutlineColor, &theme.hand_outline },
		{ MESSAGE_KEY_DateWindowColor, &theme.date_window },
		{ MESSAGE_KEY_DateTextColor, &theme.date_text },
		{ MESSAGE_KEY_IconsColor, &theme.icons },
		{ MESSAGE_KEY_BluetoothLostColor, &theme.bluetooth_lost },
	};
	bool changed = false;
	for (int i = 0; i < (int)ARRAY_LENGTH(settings); i++) {
		const Tuple *tuple = dict_find(iter, settings[i].key);
		if (!tuple) continue;
		*settings[i].color = color_from_hex(tuple->value->int32);
		changed = true;
	}
	if (!changed) return;
	persist_write_data(PERSIST_KEY_THEME, &theme, sizeof(theme));
	apply_theme();
}
///
// Deint item to free up memory when leaving watchface
///
void deinit() {
	tick_timer_service_unsubscribe();
	bluetooth_connection_service_unsubscribe();
	battery_state_service_unsubscribe();
	accel_tap_service_unsubscribe();
  layer_remove_from_parent(bitmap_layer_get_layer(battery_layer));
	bitmap_layer_destroy(battery_layer);
  layer_remove_from_parent(bitmap_layer_get_layer(bt_layer));
	bitmap_layer_destroy(bt_layer);
	unload_icons();
	layer_remove_from_parent(text_layer_get_layer(date_layer));
  text_layer_destroy(date_layer);
//  layer_remove_from_parent(text_layer_get_layer(week_layer));
//  text_layer_destroy(week_layer);
  layer_remove_from_parent(hands_layer);

	layer_destroy(hands_layer);
	gpath_destroy(minute_hand);
	gpath_destroy(hour_hand);
	layer_remove_from_parent(dial_layer);
	layer_destroy(dial_layer);
  
  
//	layer_destroy(window_layer);
  	window_destroy(window);
}
///
/// Initial watchface call
///
void init() {

	// Window init
	window = window_create();
	window_stack_push(window, true /* Animated */);
	window_layer = window_get_root_layer(window);
	window_bounds = layer_get_bounds(window_layer);
	const GPoint center = grect_center_point(&window_bounds);
	
	// Settings and icons
	load_settings();
	load_icons();
	
	// Dial init
	dial_layer = layer_create(window_bounds);
	layer_set_update_proc(dial_layer, draw_dial);
	layer_add_child(window_layer, dial_layer);
	
	// Time at init
	time_t now = time(NULL);
	current_time = localtime(&now);
	
	// Date window, vertically centered on the screen (drawn by "draw_dial")
	const GSize date_size = DATE_WINDOW_SIZE;
	date_frame = GRect(window_bounds.size.w - date_size.w - DATE_WINDOW_RIGHT_MARGIN, (window_bounds.size.h - date_size.h) / 2, date_size.w, date_size.h);
			
	// Date text init, then call "draw_date"
	// The text baseline sits DATE_FONT_SIZE below the top of the layer, so offset the layer to center the digits in the window
	const int16_t date_baseline = date_frame.origin.y + (date_size.h + DATE_DIGIT_HEIGHT) / 2;
	date_layer = text_layer_create(GRect(date_frame.origin.x, date_baseline - DATE_FONT_SIZE, date_size.w, DATE_FONT_SIZE * 3 / 2));
	text_layer_set_text_alignment(date_layer, GTextAlignmentCenter);
	text_layer_set_background_color(date_layer, GColorClear);
	text_layer_set_font(date_layer, fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ROBOTO_CONDENSED_21)));
	layer_add_child(window_layer, text_layer_get_layer(date_layer));
	layer_set_hidden(text_layer_get_layer(date_layer), hide_date);
	draw_date();
	
	// Bluetooth icon init, then call "draw_bt_icon" (doesn't call bt_connection_handler to avoid vibrate at init if bluetooth not connected)
	bt_layer = bitmap_layer_create(BLUETOOTH_FRAME);
	layer_add_child(window_layer, bitmap_layer_get_layer(bt_layer));
	bt_status = bluetooth_connection_service_peek();
	draw_bt_icon();
	
	// Pebble battery icon init, then call "battery_state_handler" with current battery state
	battery_layer = bitmap_layer_create(BATTERY_FRAME);
	layer_add_child(window_layer, bitmap_layer_get_layer(battery_layer));
	apply_layer_colors();
	battery_state_handler(battery_state_service_peek());
	
	// Show status screen on init (comment out to have battery and bluetooth status hidden at init)
	show_status();
 		
	// Watch hands init
	hour_hand = gpath_create(&HOUR_HAND_POINTS);
 	minute_hand = gpath_create(&MINUTE_HAND_POINTS);
	gpath_move_to(hour_hand, center);
 	gpath_move_to(minute_hand, center);
	hands_layer = layer_create(window_bounds);
	layer_add_child(window_layer, hands_layer);
	layer_set_update_proc(hands_layer, &draw_hands);
  

}

///
/// Main. Initiate watchapp. Subcribe to services: Time Update, Bluetooth connection status update, Battery state update, Accelerometer tap/shake event, App message recieve.
///
int main(void) {
	init();
	reset_second_hand(); // Also starts the time updates
	bluetooth_connection_service_subscribe(bt_connection_handler);
	battery_state_service_subscribe(battery_state_handler);
	accel_tap_service_subscribe(tap_handler);
	app_message_register_inbox_received(inbox_received);
	app_message_open(256, APP_MESSAGE_OUTBOX_SIZE_MINIMUM);
	app_event_loop();
	deinit();
}

