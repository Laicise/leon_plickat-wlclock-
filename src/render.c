#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include<unistd.h>
#include<string.h>
#include<strings.h>
#include<math.h>
#include<time.h>
#include<dirent.h>
#include<sys/stat.h>

#include<cairo/cairo.h>
#include<fontconfig/fontconfig.h>
#include<wayland-server.h>
#include<wayland-client.h>
#include<wayland-client-protocol.h>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include"wlclock.h"
#include"surface.h"
#include"output.h"
#include"misc.h"
#include"colour.h"
#include"render.h"

#define PI 3.141592653589793238462643383279502884

static unsigned char* font_buffer = NULL;
static stbtt_fontinfo font_info;
static bool font_loaded = false;

static uint32_t utf8_decode (const unsigned char *text, size_t *length)
{
	const unsigned char first = text[0];
	if ( first < 0x80 )
	{
		*length = 1;
		return first;
	}

	if ( (first & 0xe0) == 0xc0 && text[1] != '\0'
			&& (text[1] & 0xc0) == 0x80 )
	{
		uint32_t codepoint = ((uint32_t)(first & 0x1f) << 6)
			| (uint32_t)(text[1] & 0x3f);
		if ( codepoint >= 0x80 )
		{
			*length = 2;
			return codepoint;
		}
	}
	else if ( (first & 0xf0) == 0xe0 && text[1] != '\0'
			&& text[2] != '\0'
			&& (text[1] & 0xc0) == 0x80 && (text[2] & 0xc0) == 0x80 )
	{
		uint32_t codepoint = ((uint32_t)(first & 0x0f) << 12)
			| ((uint32_t)(text[1] & 0x3f) << 6)
			| (uint32_t)(text[2] & 0x3f);
		if ( codepoint >= 0x800 && (codepoint < 0xd800 || codepoint > 0xdfff) )
		{
			*length = 3;
			return codepoint;
		}
	}
	else if ( (first & 0xf8) == 0xf0 && text[1] != '\0'
			&& text[2] != '\0' && text[3] != '\0'
			&& (text[1] & 0xc0) == 0x80 && (text[2] & 0xc0) == 0x80
			&& (text[3] & 0xc0) == 0x80 )
	{
		uint32_t codepoint = ((uint32_t)(first & 0x07) << 18)
			| ((uint32_t)(text[1] & 0x3f) << 12)
			| ((uint32_t)(text[2] & 0x3f) << 6)
			| (uint32_t)(text[3] & 0x3f);
		if ( codepoint >= 0x10000 && codepoint <= 0x10ffff )
		{
			*length = 4;
			return codepoint;
		}
	}

	*length = 1;
	return '?';
}

static void rounded_rectangle (cairo_t *cairo, uint32_t x, uint32_t y, uint32_t w, uint32_t h,
		double tl_r, double tr_r, double bl_r, double br_r)
{
	double degrees = PI / 180.0;
	cairo_new_sub_path(cairo);
	cairo_arc(cairo, x + w - tr_r, y     + tr_r, tr_r, -90 * degrees,   0 * degrees);
	cairo_arc(cairo, x + w - br_r, y + h - br_r, br_r,   0 * degrees,  90 * degrees);
	cairo_arc(cairo, x +     bl_r, y + h - bl_r, bl_r,  90 * degrees, 180 * degrees);
	cairo_arc(cairo, x +     tl_r, y     + tl_r, tl_r, 180 * degrees, 270 * degrees);
	cairo_close_path(cairo);
}

static void draw_background (cairo_t *cairo, struct Wlclock_dimensions *dimensions, int32_t scale)
{
	if ( colour_is_transparent(&context.background_colour)
			&& colour_is_transparent(&context.border_colour) )
		return;

	int32_t w                   = scale * dimensions->w;
	int32_t h                   = scale * dimensions->h;
	int32_t center_x            = scale * dimensions->center_x;
	int32_t center_y            = scale * dimensions->center_y;
	int32_t center_size         = scale * dimensions->center_size;
	int32_t radius_top_left     = scale * context.radius_top_left;
	int32_t radius_top_right    = scale * context.radius_top_right;
	int32_t radius_bottom_left  = scale * context.radius_bottom_left;
	int32_t radius_bottom_right = scale * context.radius_bottom_right;

	/* Avoid too radii so big that they cause unexpected drawing behaviour. */
	if ( radius_top_left > center_size / 2 )
		radius_top_left = center_size / 2;
	if ( radius_top_right > center_size / 2 )
		radius_top_right = center_size / 2;
	if ( radius_bottom_left > center_size / 2 )
		radius_bottom_left = center_size / 2;
	if ( radius_bottom_right > center_size / 2 )
		radius_bottom_right = center_size / 2;

	clocklog(3, "[render] Render dimensions (scaled): size=%d cx=%d cy=%d w=%d h=%d\n",
			center_size, center_x, center_y, w, h);

	cairo_save(cairo);
	cairo_set_operator(cairo, CAIRO_OPERATOR_SOURCE);

	if ( radius_top_left == 0 && radius_top_right == 0
			&& radius_bottom_left == 0 && radius_bottom_right == 0 )
	{
		cairo_rectangle(cairo, 0, 0, w, h);
		colour_set_cairo_source(cairo, &context.background_colour);
		cairo_fill(cairo);

		if (context.border_top > 0 || context.border_bottom > 0 || context.border_left > 0 || context.border_right > 0)
		{
			colour_set_cairo_source(cairo, &context.border_colour);
			int32_t bt = scale * context.border_top;
			int32_t bb = scale * context.border_bottom;
			int32_t bl = scale * context.border_left;
			int32_t br = scale * context.border_right;

			if (bt > 0) { cairo_rectangle(cairo, 0, 0, w, bt); cairo_fill(cairo); }
			if (bb > 0) { cairo_rectangle(cairo, 0, h - bb, w, bb); cairo_fill(cairo); }
			if (bl > 0) { cairo_rectangle(cairo, 0, 0, bl, h); cairo_fill(cairo); }
			if (br > 0) { cairo_rectangle(cairo, w - br, 0, br, h); cairo_fill(cairo); }
		}
	}
	else
	{
		rounded_rectangle(cairo, 0, 0, w, h,
				radius_top_left, radius_top_right,
				radius_bottom_left, radius_bottom_right);
		colour_set_cairo_source(cairo, &context.background_colour);
		cairo_fill(cairo);

		if (context.border_left > 0)
		{
			rounded_rectangle(cairo, 0, 0, w, h,
					radius_top_left, radius_top_right,
					radius_bottom_left, radius_bottom_right);
			colour_set_cairo_source(cairo, &context.border_colour);
			cairo_set_line_width(cairo, scale * context.border_left);
			cairo_stroke(cairo);
		}
	}

	cairo_restore(cairo);
}

static bool load_font(const char *path) {
	FILE* f = fopen(path, "rb");
	if (!f) {
		clocklog(0, "ERROR: Could not open font file %s\n", path);
		return false;
	}
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);
	font_buffer = malloc(size);
	if (!font_buffer) {
		clocklog(0, "ERROR: Could not allocate memory for font buffer\n");
		fclose(f);
		return false;
	}
	size_t read_bytes = fread(font_buffer, 1, size, f);
	fclose(f);

	if (read_bytes < (size_t)size) {
		clocklog(0, "ERROR: Could not read full font file\n");
		free(font_buffer);
		font_buffer = NULL;
		return false;
	}

	int offset = stbtt_GetFontOffsetForIndex(font_buffer, 0);
	if (offset < 0) {
		clocklog(0, "ERROR: Invalid font offset in file %s\n", path);
		free(font_buffer);
		font_buffer = NULL;
		return false;
	}

	if (!stbtt_InitFont(&font_info, font_buffer, offset)) {
		clocklog(0, "ERROR: Failed to initialize font info from %s\n", path);
		free(font_buffer);
		font_buffer = NULL;
		return false;
	}

	clocklog(1, "[font] Successfully loaded font: %s\n", path);
	return true;
}

static bool find_ttf_recursive(const char *dir_path, char *found_path, size_t max_len) {
	DIR *dir = opendir(dir_path);
	if (!dir) return false;

	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL) {
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
			continue;
		}

		char path[1024];
		snprintf(path, sizeof(path), "%s/%s", dir_path, entry->d_name);

		struct stat st;
		if (stat(path, &st) == 0) {
			if (S_ISDIR(st.st_mode)) {
				if (find_ttf_recursive(path, found_path, max_len)) {
					closedir(dir);
					return true;
				}
			} else if (S_ISREG(st.st_mode)) {
				size_t len = strlen(entry->d_name);
				if (len > 4 && strcasecmp(entry->d_name + len - 4, ".ttf") == 0) {
					strncpy(found_path, path, max_len - 1);
					found_path[max_len - 1] = '\0';
					closedir(dir);
					return true;
				}
			}
		}
	}
	closedir(dir);
	return false;
}

static bool find_font_with_fontconfig (const char *family, char *found_path,
		size_t max_len)
{
	if ( ! FcInit() )
		return false;

	FcPattern *pattern = FcNameParse(
			(const FcChar8 *)(family != NULL ? family : "sans-serif"));
	if ( pattern == NULL )
		return false;

	FcConfigSubstitute(NULL, pattern, FcMatchPattern);
	FcDefaultSubstitute(pattern);

	FcResult result = FcResultNoMatch;
	FcPattern *match = FcFontMatch(NULL, pattern, &result);
	FcChar8  *file  = NULL;
	bool found = match != NULL
		&& FcPatternGetString(match, FC_FILE, 0, &file) == FcResultMatch
		&& file != NULL;

	if ( found )
	{
		snprintf(found_path, max_len, "%s", (const char *)file);
		clocklog(1, "[font] Fontconfig matched '%s' to %s\n",
				family != NULL ? family : "sans-serif", found_path);
	}

	if ( match != NULL )
		FcPatternDestroy(match);
	FcPatternDestroy(pattern);
	return found;
}

static bool lazy_load_font(void) {
	if (font_loaded) return true;

	if (context.font_path != NULL) {
		if (load_font(context.font_path)) {
			font_loaded = true;
			return true;
		}
		return false;
	}

	char found_path[1024];
	if ( find_font_with_fontconfig(context.font_name, found_path, sizeof(found_path))
			&& load_font(found_path) )
	{
		font_loaded = true;
		return true;
	}

	clocklog(1, "[font] Scanning /usr/share/fonts for a TrueType font...\n");
	if (find_ttf_recursive("/usr/share/fonts", found_path, sizeof(found_path))) {
		if (load_font(found_path)) {
			font_loaded = true;
			return true;
		}
	}

	clocklog(0, "ERROR: No TrueType font found in /usr/share/fonts. Please specify a font path using -F\n");
	return false;
}

static void format_time(char *buf, size_t max_len) {
	time_t now = time(NULL);
	struct tm *tm_info = localtime(&now);

	char strftime_fmt[256];
	size_t j = 0;
	for (size_t i = 0; context.format[i] != '\0' && j < sizeof(strftime_fmt) - 1; i++) {
		if (context.format[i] == '$') {
			strftime_fmt[j++] = '%';
		} else {
			strftime_fmt[j++] = context.format[i];
		}
	}
	strftime_fmt[j] = '\0';

	strftime(buf, max_len, strftime_fmt, tm_info);
}

static void measure_string(const char *text, float scale_x, float scale_y, int *width, int *height, int *y_offset) {
	int x = 0;
	int ascent, descent, line_gap;
	stbtt_GetFontVMetrics(&font_info, &ascent, &descent, &line_gap);

	float f_ascent = ascent * scale_y;
	float f_descent = descent * scale_y;

	const unsigned char *cursor = (const unsigned char *)text;
	while ( *cursor != '\0' )
	{
		size_t length;
		uint32_t codepoint = utf8_decode(cursor, &length);
		const unsigned char *next_cursor = cursor + length;
		size_t next_length;
		uint32_t next_codepoint = *next_cursor != '\0'
			? utf8_decode(next_cursor, &next_length)
			: 0;
		(void)next_length;

		int advance, lsb;
		stbtt_GetCodepointHMetrics(&font_info, codepoint, &advance, &lsb);

		if ( next_codepoint != 0 )
			x += stbtt_GetCodepointKernAdvance(
					&font_info, codepoint, next_codepoint) * scale_x;
		x += advance * scale_x;
		cursor = next_cursor;
	}

	*width = x;
	*height = (int)(f_ascent - f_descent);
	*y_offset = (int)f_ascent;
}

static void draw_glyph_cairo(cairo_t *cr, float x, float y, int codepoint, float scale_x, float scale_y, struct Wlclock_colour *color) {
	int x0, y0, x1, y1;
	stbtt_GetCodepointBitmapBox(&font_info, codepoint, scale_x, scale_y, &x0, &y0, &x1, &y1);

	int w = x1 - x0;
	int h = y1 - y0;
	if (w <= 0 || h <= 0) return;

	unsigned char *bitmap = malloc(w * h);
	if (!bitmap) return;

	stbtt_MakeCodepointBitmap(&font_info, bitmap, w, h, w, scale_x, scale_y, codepoint);

	cairo_surface_t *surf = cairo_get_target(cr);
	cairo_surface_flush(surf);

	unsigned char *data = cairo_image_surface_get_data(surf);
	int stride = cairo_image_surface_get_stride(surf);
	int surf_w = cairo_image_surface_get_width(surf);
	int surf_h = cairo_image_surface_get_height(surf);

	int start_x = (int)(x + x0);
	int start_y = (int)(y + y0);

	for (int gy = 0; gy < h; gy++) {
		int py = start_y + gy;
		if (py < 0 || py >= surf_h) continue;

		uint32_t *row = (uint32_t *)(data + py * stride);
		for (int gx = 0; gx < w; gx++) {
			int px = start_x + gx;
			if (px < 0 || px >= surf_w) continue;

			unsigned char alpha = bitmap[gy * w + gx];
			if (alpha == 0) continue;

			uint32_t orig = row[px];
			unsigned char orig_a = (orig >> 24) & 0xFF;
			unsigned char orig_r = (orig >> 16) & 0xFF;
			unsigned char orig_g = (orig >> 8) & 0xFF;
			unsigned char orig_b = orig & 0xFF;

			unsigned char r = (unsigned char)(color->r * 255.0);
			unsigned char g = (unsigned char)(color->g * 255.0);
			unsigned char b = (unsigned char)(color->b * 255.0);
			unsigned char a = (unsigned char)(color->a * alpha);

			unsigned char src_r = (r * a) / 255;
			unsigned char src_g = (g * a) / 255;
			unsigned char src_b = (b * a) / 255;
			unsigned char src_a = a;

			unsigned char out_a = src_a + (orig_a * (255 - src_a) + 127) / 255;
			unsigned char out_r = src_r + (orig_r * (255 - src_a) + 127) / 255;
			unsigned char out_g = src_g + (orig_g * (255 - src_a) + 127) / 255;
			unsigned char out_b = src_b + (orig_b * (255 - src_a) + 127) / 255;

			row[px] = (out_a << 24) | (out_r << 16) | (out_g << 8) | out_b;
		}
	}

	cairo_surface_mark_dirty(surf);
	free(bitmap);
}

static void draw_string(cairo_t *cr, float start_x, float start_y, const char *text, float scale_x, float scale_y, struct Wlclock_colour *color) {
	int ascent, descent, line_gap;
	stbtt_GetFontVMetrics(&font_info, &ascent, &descent, &line_gap);
	float f_ascent = ascent * scale_y;

	float curr_x = start_x;
	float baseline_y = start_y + f_ascent;

	const unsigned char *cursor = (const unsigned char *)text;
	while ( *cursor != '\0' )
	{
		size_t length;
		uint32_t codepoint = utf8_decode(cursor, &length);
		const unsigned char *next_cursor = cursor + length;
		size_t next_length;
		uint32_t next_codepoint = *next_cursor != '\0'
			? utf8_decode(next_cursor, &next_length)
			: 0;
		(void)next_length;

		int advance, lsb;
		stbtt_GetCodepointHMetrics(&font_info, codepoint, &advance, &lsb);

		draw_glyph_cairo(cr, curr_x, baseline_y, codepoint, scale_x, scale_y, color);

		if ( next_codepoint != 0 )
			curr_x += stbtt_GetCodepointKernAdvance(
					&font_info, codepoint, next_codepoint) * scale_x;
		curr_x += advance * scale_x;
		cursor = next_cursor;
	}
}

static void clear_buffer (cairo_t *cairo)
{
	cairo_save(cairo);
	cairo_set_operator(cairo, CAIRO_OPERATOR_CLEAR);
	cairo_paint(cairo);
	cairo_restore(cairo);
}

void render_background_frame (struct Wlclock_surface *surface)
{
	if (! lazy_load_font())
		return;

	struct Wlclock_output *output = surface->output;
	uint32_t               scale  = output->scale;

	char time_str[256];
	format_time(time_str, sizeof(time_str));

	float scale_factor = stbtt_ScaleForPixelHeight(&font_info, context.font_size);
	int text_w = 0, text_h = 0, y_offset = 0;
	measure_string(time_str, scale_factor, scale_factor, &text_w, &text_h, &y_offset);

	int32_t req_w = text_w + context.margin_left + context.margin_right + context.border_left + context.border_right;
	int32_t req_h = text_h + context.margin_top + context.margin_bottom + context.border_top + context.border_bottom;
	int32_t center_x = context.border_left + context.margin_left;
	int32_t center_y = context.border_top + context.margin_top;

	if (surface->dimensions.w != req_w || surface->dimensions.h != req_h)
	{
		surface->dimensions.w = req_w;
		surface->dimensions.h = req_h;
		surface->dimensions.center_x = center_x;
		surface->dimensions.center_y = center_y;
		surface->dimensions.center_size = text_h;

		zwlr_layer_surface_v1_set_size(surface->layer_surface, req_w, req_h);
		wl_subsurface_set_position(surface->subsurface, center_x, center_y);
		wl_surface_commit(surface->background_surface);
	}

	clocklog(2, "[render] Render background frame: global_name=%d\n",
			output->global_name);

	if (! next_buffer(&surface->current_background_buffer, context.shm,
				surface->background_buffers,
				surface->dimensions.w * scale,
				surface->dimensions.h * scale))
		return;
	surface->current_background_buffer->busy = true;

	cairo_t *cairo = surface->current_background_buffer->cairo;
	clear_buffer(cairo);

	draw_background(cairo, &surface->dimensions, scale);

	wl_surface_set_buffer_scale(surface->background_surface, scale);
	wl_surface_damage_buffer(surface->background_surface, 0, 0, INT32_MAX, INT32_MAX);
	wl_surface_attach(surface->background_surface, surface->current_background_buffer->buffer, 0, 0);
}

void render_digital_frame (struct Wlclock_surface *surface)
{
	if (! font_loaded) return;

	struct Wlclock_output *output = surface->output;
	uint32_t               scale  = output->scale;

	char time_str[256];
	format_time(time_str, sizeof(time_str));

	float scaled_font_size = context.font_size * scale;
	float scale_factor = stbtt_ScaleForPixelHeight(&font_info, scaled_font_size);

	int text_w = 0, text_h = 0, y_offset = 0;
	measure_string(time_str, scale_factor, scale_factor, &text_w, &text_h, &y_offset);

	int32_t wayland_text_w = text_w / scale;
	if (wayland_text_w <= 0) wayland_text_w = 1;
	int32_t wayland_text_h = text_h / scale;
	if (wayland_text_h <= 0) wayland_text_h = 1;

	clocklog(2, "[render] Render hands frame: global_name=%d\n",
			output->global_name);

	if (! next_buffer(&surface->current_hands_buffer, context.shm,
				surface->hands_buffers,
				wayland_text_w * scale,
				wayland_text_h * scale))
		return;
	surface->current_hands_buffer->busy = true;

	cairo_t *cairo = surface->current_hands_buffer->cairo;
	clear_buffer(cairo);

	draw_string(cairo, 0, 0, time_str, scale_factor, scale_factor, &context.clock_colour);

	wl_surface_set_buffer_scale(surface->hands_surface, scale);
	wl_surface_damage_buffer(surface->hands_surface, 0, 0, INT32_MAX, INT32_MAX);
	wl_surface_attach(surface->hands_surface, surface->current_hands_buffer->buffer, 0, 0);
}

void init_digital_clock_dimensions (void)
{
	if (! lazy_load_font())
		return;

	char time_str[256];
	format_time(time_str, sizeof(time_str));

	float scale_factor = stbtt_ScaleForPixelHeight(&font_info, context.font_size);
	int text_w = 0, text_h = 0, y_offset = 0;
	measure_string(time_str, scale_factor, scale_factor, &text_w, &text_h, &y_offset);

	context.dimensions.w = text_w + context.margin_left + context.margin_right + context.border_left + context.border_right;
	context.dimensions.h = text_h + context.margin_top + context.margin_bottom + context.border_top + context.border_bottom;
	context.dimensions.center_x = context.border_left + context.margin_left;
	context.dimensions.center_y = context.border_top + context.margin_top;
	context.dimensions.center_size = text_h;
}
