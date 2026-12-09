/* Uze2A03-style player display. Included after UzeMOD.h.
 * Eight amplitude bars with peak hold; this is not a frequency analyzer.
 * GPL-3.0-or-later, like UzeMOD and Uze2A03.
 */
#ifndef UZEMOD_PLAYER_UI_H
#define UZEMOD_PLAYER_UI_H

#define SONG_TITLE_CHARS 20
#define SONG_TITLE_VISIBLE_CHARS 18
#define SONG_TITLE_HOLD_START 120
#define SONG_TITLE_SCROLL_RATE 8
#define SONG_TITLE_GAP 3
#define VIZ_BARS 8
#define VIZ_TILE_COLUMNS 4
#define VIZ_TOTAL_TILES 8
#define VIZ_X 0
#define VIZ_Y 0
#define VIZ_COLOR_BG 0x00
#define VIZ_COLOR_BAR 0xAD
#define VIZ_COLOR_PEAK 0xFF

#if RAM_TILES_COUNT < (VIZ_TOTAL_TILES + 4)
#error The visualizer needs eight user tiles and four cursor tiles
#endif

static char song_title[SONG_TITLE_CHARS + 1];
static u8 song_title_len, song_title_scroll, song_title_hold, song_title_tick;
static u8 viz_level[VIZ_BARS], viz_peak[VIZ_BARS], viz_peak_hold[VIZ_BARS];
static u8 viz_last_level[VIZ_BARS], viz_last_peak[VIZ_BARS];

static void ResetSongTitleScroll(void){
	song_title_scroll = song_title_tick = 0;
	song_title_hold = SONG_TITLE_HOLD_START;
}

static void CacheSongTitle(void){
	SpiRamReadInto((u8)(MOD_BASE >> 16), (u16)MOD_BASE, song_title, SONG_TITLE_CHARS);
	song_title[SONG_TITLE_CHARS] = 0;
	song_title_len = 0;
	while(song_title_len < SONG_TITLE_CHARS && song_title[song_title_len]){
		unsigned char c = song_title[song_title_len];
		if(c < 32 || c > 126) song_title[song_title_len] = ' ';
		song_title_len++;
	}
	while(song_title_len && song_title[song_title_len - 1] == ' ')
		song_title_len--;
	song_title[song_title_len] = 0;
	ResetSongTitleScroll();
}

static void UpdateSongTitleScroll(void){
	if(song_title_len <= SONG_TITLE_VISIBLE_CHARS) return;
	if(song_title_scroll == 0 && song_title_hold){
		song_title_hold--;
		return;
	}
	if(++song_title_tick < SONG_TITLE_SCROLL_RATE) return;
	song_title_tick = 0;
	if(++song_title_scroll >= song_title_len + SONG_TITLE_GAP)
		ResetSongTitleScroll();
}

static void PrintSongTitle(u8 x, u8 y, u8 len){
	for(u8 i = 0; i < len; i++){
		u8 idx = i;
		if(song_title_len > len){
			idx += song_title_scroll;
			if(idx >= song_title_len + SONG_TITLE_GAP) idx -= song_title_len + SONG_TITLE_GAP;
		}
		UMPrintChar(x + i, y, idx < song_title_len ? song_title[idx] : ' ');
	}
}

static u8 VizScaleLevel(u16 v, u8 shift){
	v >>= shift;
	if(v > 16)
		v = 16;
	return (u8)v;
}


static void VizClearTile(u8 *tile){
	for(u8 i = 0; i < 64; i++)
		tile[i] = VIZ_COLOR_BG;
}


static void VizDrawPackedBarPair(u8 pair, u8 left_level, u8 left_peak, u8 right_level, u8 right_peak){
	u8 *top = GetUserRamTile(pair);
	u8 *bot = GetUserRamTile(pair + VIZ_TILE_COLUMNS);

	VizClearTile(top);
	VizClearTile(bot);

	if(left_level > 16)
		left_level = 16;
	if(left_peak > 16)
		left_peak = 16;
	if(right_level > 16)
		right_level = 16;
	if(right_peak > 16)
		right_peak = 16;

	for(u8 gy = 0; gy < 16; gy++) {
		u8 *tile = (gy < 8) ? top : bot;
		u8 row = (gy < 8) ? gy : (u8)(gy - 8);
		u8 h = (u8)(15 - gy);
		u16 row_off = (u16)row * 8u;

		if(left_level > h){
			tile[row_off + 0] = VIZ_COLOR_BAR;
			tile[row_off + 1] = VIZ_COLOR_BAR;
			tile[row_off + 2] = VIZ_COLOR_BAR;
		}
		if(right_level > h){
			tile[row_off + 4] = VIZ_COLOR_BAR;
			tile[row_off + 5] = VIZ_COLOR_BAR;
			tile[row_off + 6] = VIZ_COLOR_BAR;
		}

		if(left_peak && (left_peak == (u8)(16 - gy))){
			tile[row_off + 0] = VIZ_COLOR_PEAK;
			tile[row_off + 1] = VIZ_COLOR_PEAK;
			tile[row_off + 2] = VIZ_COLOR_PEAK;
		}
		if(right_peak && (right_peak == (u8)(16 - gy))){
			tile[row_off + 4] = VIZ_COLOR_PEAK;
			tile[row_off + 5] = VIZ_COLOR_PEAK;
			tile[row_off + 6] = VIZ_COLOR_PEAK;
		}
	}
}


static void ResetVisualizer(void){
	for(u8 i = 0; i < VIZ_BARS; i++) {
		viz_level[i] = 0;
		viz_peak[i] = 0;
		viz_peak_hold[i] = 0;
		viz_last_level[i] = 0xFF;
		viz_last_peak[i] = 0xFF;
	}
}


static void SetRamTileRaw(u8 x, u8 y, u8 t){
	vram[x + (VRAM_TILES_H * y)] = t;
}


static void InitVisualizer(void){
	SetUserRamTilesCount(VIZ_TOTAL_TILES);
	ResetVisualizer();
	for(u8 i = 0; i < VIZ_TILE_COLUMNS; i++) {
		VizDrawPackedBarPair(i, 0, 0, 0, 0);
		SetRamTileRaw(VIZ_X + i, VIZ_Y + 0, i);
		SetRamTileRaw(VIZ_X + i, VIZ_Y + 1, i + VIZ_TILE_COLUMNS);
	}
}


static void DecayVisualizer(void){
	for(u8 i = 0; i < VIZ_BARS; i++) {
		if(viz_level[i])
			viz_level[i]--;

		if(viz_peak_hold[i])
			viz_peak_hold[i]--;
		else if(viz_peak[i])
			viz_peak[i]--;

		if(viz_peak[i] < viz_level[i]) {
			viz_peak[i] = viz_level[i];
			viz_peak_hold[i] = 10;
		}
	}
}


static void AnalyzeVisualizerBuffer(u16 base){
	u16 step = BUFFER_SIZE / VIZ_BARS;
	if(step == 0)
		step = 1;

	for(u8 b = 0; b < VIZ_BARS; b++) {
		u16 start = (u16)(b * step);
		u16 end = (b == (VIZ_BARS - 1)) ? BUFFER_SIZE : (u16)(start + step);
		s16 prev = 0;
		s16 minv = 32767;
		s16 maxv = -32768;
		u16 dacc = 0;
		u16 count = 0;

		for(u16 i = start; i < end; i += 8) {
			s16 s = (s16)mix_buf[base + i] - 128;
			if(s < minv) minv = s;
			if(s > maxv) maxv = s;
			if(count)
				dacc += (u16)abs(s - prev);
			prev = s;
			count++;
		}

		u16 p2p = (u16)(maxv - minv);
		u16 energy = p2p + (dacc >> 1);
		u8 target = VizScaleLevel(energy, 3);

		if(target > viz_level[b])
			viz_level[b] = target;
		else if(viz_level[b] > 0)
			viz_level[b]--;

		if(viz_level[b] >= viz_peak[b]) {
			viz_peak[b] = viz_level[b];
			viz_peak_hold[b] = 10;
		}else if(viz_peak_hold[b]) {
			viz_peak_hold[b]--;
		}else if(viz_peak[b]) {
			viz_peak[b]--;
		}
	}
}


static void DrawVisualizer(void){
	static u8 next_pair;
	u8 pair = next_pair;
	next_pair = (next_pair + 1) % VIZ_TILE_COLUMNS;
	u8 li = (u8)(pair << 1);
	u8 ri = (u8)(li + 1);
	if(viz_level[li] != viz_last_level[li] ||
	   viz_peak[li] != viz_last_peak[li] ||
	   viz_level[ri] != viz_last_level[ri] ||
	   viz_peak[ri] != viz_last_peak[ri]) {
		VizDrawPackedBarPair(pair, viz_level[li], viz_peak[li], viz_level[ri], viz_peak[ri]);
		viz_last_level[li] = viz_level[li];
		viz_last_peak[li] = viz_peak[li];
		viz_last_level[ri] = viz_level[ri];
		viz_last_peak[ri] = viz_peak[ri];
	}
}


static void MapVisualizer(void){
	for(u8 i = 0; i < VIZ_TILE_COLUMNS; i++){
		SetRamTileRaw(VIZ_X + i, VIZ_Y, i);
		SetRamTileRaw(VIZ_X + i, VIZ_Y + 1, i + VIZ_TILE_COLUMNS);
	}
}

static void UpdatePlayerDisplay(u16 base, u8 playing){
	static u8 frame;
	u8 prev = song_title_scroll;
	UpdateSongTitleScroll();
	if(prev != song_title_scroll)
		PrintSongTitle(CONT_BAR_X / 8, CONT_BAR_Y / 8 + 2, SONG_TITLE_VISIBLE_CHARS);
	if((++frame & 3) == 0){
		if(playing) AnalyzeVisualizerBuffer(base);
		else DecayVisualizer();
	}
	DrawVisualizer();
}

#endif
