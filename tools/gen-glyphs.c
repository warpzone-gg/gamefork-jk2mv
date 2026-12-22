// Renders the kit's controller glyphs and keycaps into TGA files for the UI
// (assets/gfx/wz/pad/<family>/<name>.tga). Run by scripts/gen-glyphs.sh when
// libwarpzone's glyphs change; the TGAs are checked in.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "warpzone.h"

static void write_tga(const char *path, const uint8_t *rgba, int w, int h) {
	FILE *f = fopen(path, "wb");
	uint8_t hdr[18] = {0};
	int x, y;
	if (!f) { perror(path); exit(1); }
	hdr[2] = 2; hdr[12] = w & 255; hdr[13] = w >> 8; hdr[14] = h & 255; hdr[15] = h >> 8;
	hdr[16] = 32; hdr[17] = 8 | 0x20;	// top-left origin, 8 alpha bits
	fwrite(hdr, 1, 18, f);
	for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
		const uint8_t *p = rgba + (y * w + x) * 4;
		uint8_t bgra[4] = { p[2], p[1], p[0], p[3] };
		fwrite(bgra, 1, 4, f);
	}
	fclose(f);
}

int main(int argc, char **argv) {
	static const char *pad[] = { "south", "east", "west", "north", "lb", "rb", "lt", "rt", "view", "menu",
		"dpad", "dpad-updown", "dpad-leftright", "ls", "rs", NULL };
	static const char *keys[] = { "key:esc", "key:enter", "key:M", "key:G", "key:P", "key:Q", "key:tab",
		"key:space", "key:backspace", "key:up", "key:down", "key:left", "key:right", NULL };
	static const char *fam[] = { "xbox", "playstation", "nintendo" };
	const char *out = argc > 1 ? argv[1] : "assets/gfx/wz/pad";
	const uint32_t H = 64;
	int f, i;
	FILE *idx;
	char path[512];
	snprintf(path, sizeof(path), "%s/sizes.txt", out);
	idx = fopen(path, "w");
	for (f = 0; f < 3; f++) {
		wz_glyph_style st = { (uint32_t)f, 0, 0, 0 };
		for (i = 0; pad[i]; i++) {
			uint32_t w = wz_glyph_width(pad[i], H, &st);
			size_t cap = (size_t)w * H * 4;
			uint8_t *buf = calloc(1, cap);
			if (!w || !wz_glyph_render(pad[i], H, &st, buf, cap)) { fprintf(stderr, "no glyph %s\n", pad[i]); return 1; }
			snprintf(path, sizeof(path), "%s/%s/%s.tga", out, fam[f], pad[i]);
			write_tga(path, buf, (int)w, (int)H);
			if (f == 0) fprintf(idx, "%s %u %u\n", pad[i], w, H);
			free(buf);
		}
	}
	for (i = 0; keys[i]; i++) {
		uint32_t w = wz_glyph_width(keys[i], H, NULL);
		size_t cap = (size_t)w * H * 4;
		uint8_t *buf = calloc(1, cap);
		if (!w || !wz_glyph_render(keys[i], H, NULL, buf, cap)) { fprintf(stderr, "no glyph %s\n", keys[i]); return 1; }
		snprintf(path, sizeof(path), "%s/key/%s.tga", out, keys[i] + 4);
		write_tga(path, buf, (int)w, (int)H);
		fprintf(idx, "%s %u %u\n", keys[i], w, H);
		free(buf);
	}
	fclose(idx);
	return 0;
}
