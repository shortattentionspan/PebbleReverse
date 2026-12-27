#include "dial.h"

// The dial was designed for a 144x168 screen. Positions are given in those
// coordinates and scaled to the actual screen.
#define DESIGN_W 144
#define DESIGN_H 168

// Strokes are given on a small grid: 16x16 for numerals, 5x5 for the badge.
#define NUMERAL_GRID 16
#define BADGE_GRID 5

// A horizontal or vertical stroke between two grid points, with the corners to round off
typedef struct {
	int8_t x0, y0, x1, y1;
	uint8_t corners;
} Stroke;

typedef struct {
	const Stroke *strokes;
	uint8_t num_strokes;
	bool has_diagonal;
	GPoint diagonal[2];
} Glyph;

typedef struct {
	uint8_t digit;
	uint8_t x, y;
} Numeral;

#define TL GCornerTopLeft
#define TR GCornerTopRight
#define BL GCornerBottomLeft
#define BR GCornerBottomRight

static const Stroke S0[] = { { 0, 0, 16, 0, TL | TR }, { 0, 16, 16, 16, BL | BR }, { 0, 0, 0, 16, TL | BL }, { 16, 0, 16, 16, TR | BR } };
static const Stroke S1[] = { { 5, 0, 5, 16, 0 } };
static const Stroke S2[] = { { 0, 0, 16, 0, TL | TR }, { 0, 0, 0, 2, TL }, { 16, 0, 16, 8, TR | BR }, { 0, 8, 16, 8, TL | BR }, { 0, 8, 0, 16, TL }, { 0, 16, 16, 16, 0 } };
static const Stroke S3[] = { { 0, 0, 16, 0, TL | TR }, { 0, 0, 0, 2, TL }, { 16, 0, 16, 16, TR | BR }, { 3, 8, 16, 8, 0 }, { 0, 16, 16, 16, BL | BR }, { 0, 15, 0, 16, BL } };
static const Stroke S4[] = { { 12, 0, 12, 16, 0 }, { 0, 11, 16, 11, 0 } };
static const Stroke S5[] = { { 0, 0, 16, 0, 0 }, { 0, 0, 0, 8, 0 }, { 0, 8, 16, 8, TR }, { 16, 8, 16, 16, TR | BR }, { 0, 16, 16, 16, BL | BR }, { 0, 14, 0, 16, BL } };
static const Stroke S6[] = { { 0, 0, 13, 0, TL }, { 0, 0, 0, 16, TL | BL }, { 0, 8, 16, 8, TR }, { 16, 8, 16, 16, TR | BR }, { 0, 16, 16, 16, BL | BR } };
static const Stroke S7[] = { { 0, 0, 13, 0, TR }, { 13, 0, 13, 16, TR } };
static const Stroke S8[] = { { 0, 0, 16, 0, TL | TR }, { 0, 0, 0, 16, TL | BL }, { 16, 0, 16, 16, TR | BR }, { 0, 8, 16, 8, 0 }, { 0, 16, 16, 16, BL | BR } };
static const Stroke S9[] = { { 0, 0, 16, 0, TL | TR }, { 0, 0, 0, 8, TL | BL }, { 0, 8, 16, 8, BL }, { 16, 0, 16, 16, TR | BR }, { 0, 16, 16, 16, BL | BR } };

#define GLYPH(s) { .strokes = s, .num_strokes = ARRAY_LENGTH(s) }
#define GLYPH_DIAGONAL(s, ...) { .strokes = s, .num_strokes = ARRAY_LENGTH(s), .has_diagonal = true, .diagonal = { __VA_ARGS__ } }
static const Glyph DIGITS[] = {
	GLYPH(S0), GLYPH_DIAGONAL(S1, { 5, 0 }, { 0, 5 }), GLYPH(S2), GLYPH(S3), GLYPH_DIAGONAL(S4, { 12, 0 }, { 0, 11 }),
	GLYPH(S5), GLYPH(S6), GLYPH(S7), GLYPH(S8), GLYPH(S9),
};

// Top left stroke center of each digit
static const Numeral NUMERALS[] = {
	{ 1, 56, 8 }, { 2, 67, 8 },                // 12
	{ 1, 29, 8 },                              // 1
	{ 2, 8, 43 },                              // 2
	{ 3, 8, 76 },                              // 3
	{ 4, 8, 110 },                             // 4
	{ 5, 26, 144 },                            // 5
	{ 6, 64, 144 },                            // 6
	{ 7, 105, 144 },                           // 7
	{ 8, 119, 110 },                           // 8
	{ 9, 119, 76 },                            // 9
	{ 1, 109, 43 }, { 0, 120, 43 },            // 10
	{ 1, 105, 8 }, { 1, 115, 8 },              // 11
};

static const Stroke BADGE_P[] = { { 0, 0, 0, 7, 0 }, { 0, 0, 5, 0, 0 }, { 5, 0, 5, 5, 0 }, { 0, 5, 5, 5, 0 } };
static const Stroke BADGE_E[] = { { 0, 0, 0, 5, 0 }, { 0, 0, 5, 0, 0 }, { 5, 0, 5, 3, 0 }, { 0, 3, 5, 3, 0 }, { 0, 5, 5, 5, 0 } };
static const Stroke BADGE_B[] = { { 0, -2, 0, 5, 0 }, { 0, 0, 5, 0, 0 }, { 5, 0, 5, 5, 0 }, { 0, 5, 5, 5, 0 } };
static const Stroke BADGE_L[] = { { 0, -2, 0, 5, 0 }, { 0, 5, 1, 5, 0 } };
static const Glyph BADGE[] = { GLYPH(BADGE_P), GLYPH(BADGE_E), GLYPH(BADGE_B), GLYPH(BADGE_B), GLYPH(BADGE_L), GLYPH(BADGE_E) };
#define BADGE_Y 47
#define BADGE_L_INDEX 4

// n * num / den, rounded to the nearest integer
static int scale(int n, int num, int den) {
	const int v = n * num;
	return (v >= 0 ? v + den / 2 : v - den / 2) / den;
}

// Draws a slanted bar as 1px lines next to each other, spread along x or y
static void draw_bar(GContext *ctx, GPoint a, GPoint b, int thickness, bool spread_x) {
	// Antialiased lines leave gaps between each other, so fill the bar first and smooth its edges afterwards
	for (int smooth = 0; smooth <= PBL_IF_COLOR_ELSE(1, 0); smooth++) {
		graphics_context_set_antialiased(ctx, smooth);
		for (int i = 0; i < thickness; i += smooth && thickness > 1 ? thickness - 1 : 1) {
			const int k = i - thickness / 2;
			const GPoint d = spread_x ? GPoint(k, 0) : GPoint(0, k);
			graphics_draw_line(ctx, GPoint(a.x + d.x, a.y + d.y), GPoint(b.x + d.x, b.y + d.y));
		}
	}
}

static void draw_glyph(GContext *ctx, const Glyph *glyph, GPoint origin, int size, int grid, int width, GColor color, GColor background) {
	graphics_context_set_fill_color(ctx, color);
	graphics_context_set_stroke_color(ctx, color);
	if (glyph->has_diagonal) {
		GPoint p[2];
		for (int i = 0; i < 2; i++) {
			p[i] = GPoint(origin.x - 1 + scale(glyph->diagonal[i].x, size, grid), origin.y + scale(glyph->diagonal[i].y, size, grid));
		}
		draw_bar(ctx, p[0], p[1], width + 1, false);
	}
	// Strokes first, then take single pixels off the corners
	graphics_context_set_stroke_color(ctx, background);
	for (int corners = 0; corners < 2; corners++) {
		for (int i = 0; i < glyph->num_strokes; i++) {
			const Stroke *s = &glyph->strokes[i];
			const int left = origin.x + scale(s->x0, size, grid) - width / 2, right = origin.x + scale(s->x1, size, grid) - width / 2 + width;
			const int top = origin.y + scale(s->y0, size, grid) - width / 2, bottom = origin.y + scale(s->y1, size, grid) - width / 2 + width;
			if (!corners) {
				graphics_fill_rect(ctx, GRect(left, top, right - left, bottom - top), 0, GCornerNone);
				continue;
			}
			if (s->corners & TL) graphics_draw_pixel(ctx, GPoint(left, top));
			if (s->corners & TR) graphics_draw_pixel(ctx, GPoint(right - 1, top));
			if (s->corners & BL) graphics_draw_pixel(ctx, GPoint(left, bottom - 1));
			if (s->corners & BR) graphics_draw_pixel(ctx, GPoint(right - 1, bottom - 1));
		}
	}
}

// Distance from the middle of an edge at which the ray crosses the line "depth" pixels in from it
static int ray_offset(int half, int depth, int32_t along, int32_t toward, bool round) {
	return ((half - depth) * along + (round ? toward / 2 : 0)) / toward;
}

// 60 radial marks around the edge. Drawn too long, the inside is cleared afterwards.
static void draw_ticks(GContext *ctx, GRect bounds, const Theme *theme) {
	const int w = bounds.size.w, h = bounds.size.h;
	const int cx = w / 2, cy = h / 2;
	const int band = scale(4, w, DESIGN_W);
	const int major = scale(4, w, DESIGN_W);
	const int minor = w >= 200 ? 2 : 1;
	const int outer = -band, inner = band * 3;

	graphics_context_set_stroke_width(ctx, 1);
	for (int minute = 0; minute < 60; minute++) {
		const int32_t angle = TRIG_MAX_ANGLE * minute / 60;
		const int32_t s = sin_lookup(angle), c = cos_lookup(angle);
		const bool left = s < 0, bottom = c < 0;
		const int32_t as = left ? -s : s, ac = bottom ? -c : c;
		const int width = minute % 5 ? minor : major;
		const bool even = width % 2 == 0;
		const bool on_side = as * cy > ac * cx;
		GPoint p[2];
		for (int i = 0; i < 2; i++) {
			const int depth = i ? inner : outer;
			int dx, dy;
			if (on_side) {
				dx = cx - depth;
				dy = ray_offset(cx, depth, ac, as, even);
			} else {
				dx = ray_offset(cy, depth, as, ac, even);
				dy = cy - depth;
			}
			// An even number of lines is centered between two pixels, an odd number on a pixel that needs mirroring
			const int mx = !on_side && even ? 0 : 1, my = on_side && even ? 0 : 1;
			p[i] = GPoint(left ? cx - mx - dx : cx + dx, bottom ? cy + dy : cy - my - dy);
		}
		graphics_context_set_stroke_color(ctx, minute % 5 ? theme->minor_ticks : theme->major_ticks);
		draw_bar(ctx, p[0], p[1], width, !on_side);
	}
	graphics_context_set_fill_color(ctx, theme->background);
	graphics_fill_rect(ctx, GRect(band, band, w - 2 * band, h - 2 * band), 0, GCornerNone);
}

static void draw_badge(GContext *ctx, GRect bounds, const Theme *theme) {
	const int size = scale(BADGE_GRID, bounds.size.w, DESIGN_W);
	const int advance = scale(7, bounds.size.w, DESIGN_W);
	const int advance_l = scale(3, bounds.size.w, DESIGN_W);
	const int width = 4 * advance + advance_l + size + 1;
	GPoint origin = GPoint((bounds.size.w - width + 1) / 2, BADGE_Y * bounds.size.h / DESIGN_H);
	for (int i = 0; i < (int)ARRAY_LENGTH(BADGE); i++) {
		draw_glyph(ctx, &BADGE[i], origin, size, BADGE_GRID, 1, theme->badge, theme->background);
		origin.x += i == BADGE_L_INDEX ? advance_l : advance;
	}
}

void dial_draw(GContext *ctx, GRect bounds, const Theme *theme, bool show_badge, bool show_nine) {
	graphics_context_set_fill_color(ctx, theme->background);
	graphics_fill_rect(ctx, bounds, 0, GCornerNone);
	draw_ticks(ctx, bounds, theme);

	const int size = scale(NUMERAL_GRID, bounds.size.w, DESIGN_W);
	const int width = scale(2, bounds.size.w, DESIGN_W);
	for (int i = 0; i < (int)ARRAY_LENGTH(NUMERALS); i++) {
		const Numeral *n = &NUMERALS[i];
		if (n->digit == 9 && !show_nine) continue;
		const GPoint origin = GPoint(n->x * bounds.size.w / DESIGN_W, n->y * bounds.size.h / DESIGN_H);
		draw_glyph(ctx, &DIGITS[n->digit], origin, size, NUMERAL_GRID, width, theme->numerals, theme->background);
	}
	if (show_badge) draw_badge(ctx, bounds, theme);
}
