/* Host checks for title boundaries, tile ownership and display decay. */
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef int16_t s16;
#define RAM_TILES_COUNT 12
#define MOD_BASE 0
#define BUFFER_SIZE 262
#define VRAM_TILES_H 32
#define CONT_BAR_X 40
#define CONT_BAR_Y 0
static u8 mix_buf[524], vram[32 * 15], ram_tiles[12 * 64];
static char source_title[20], screen[32 * 15];
static u8 user_tiles;
static void SpiRamReadInto(u8 bank, u16 addr, void *dst, u16 len){
    assert(bank == 0 && addr == 0 && len == 20);
    memcpy(dst, source_title, len);
}
static void UMPrintChar(u8 x, u8 y, char c){
    assert(x < 32 && y < 15);
    screen[y * 32 + x] = c;
}
static u8 *GetUserRamTile(u8 t){ assert(t < 8); return ram_tiles + 64 * t; }
static void SetUserRamTilesCount(u8 n){ user_tiles = n; }
#include "../PlayerUi.h"
int main(void){
    memset(ram_tiles, 0x72, sizeof ram_tiles);
    InitVisualizer(); MapVisualizer();
    assert(user_tiles == 8);
    for(unsigned i = 512; i < sizeof ram_tiles; ++i) assert(ram_tiles[i] == 0x72);
    for(unsigned i = 0; i < 4; ++i){ assert(vram[i] == i); assert(vram[32 + i] == i + 4); }
    memcpy(source_title, "ABCDEFGHIJKLMNOPQRST", 20); CacheSongTitle();
    assert(song_title_len == 20 && song_title[20] == 0);
    memset(screen, '#', sizeof screen); PrintSongTitle(5, 2, 18);
    assert(!memcmp(screen + 69, "ABCDEFGHIJKLMNOPQR", 18));
    assert(screen[68] == '#' && screen[87] == '#'); /* timer untouched */
    for(unsigned i = 0; i < 120; ++i) UpdateSongTitleScroll();
    assert(song_title_scroll == 0);
    for(unsigned i = 0; i < 8; ++i) UpdateSongTitleScroll();
    PrintSongTitle(5, 2, 18); assert(!memcmp(screen + 69, "BCDEFGHIJKLMNOPQRS", 18));
    song_title_scroll = 20; PrintSongTitle(5, 2, 18);
    assert(!memcmp(screen + 69, "   ABCDEFGHIJKLMNO", 18));
    song_title_scroll = 22; song_title_tick = 7; UpdateSongTitleScroll();
    assert(song_title_scroll == 0 && song_title_hold == 120);
    memset(source_title, ' ', 20); memcpy(source_title, "SHORT", 5); CacheSongTitle();
    assert(song_title_len == 5);
    for(unsigned i = 0; i < 400; ++i) UpdateSongTitleScroll();
    assert(song_title_scroll == 0);
    source_title[0] = 1; source_title[1] = (char)255; source_title[2] = 0; CacheSongTitle();
    assert(song_title_len == 0); PrintSongTitle(5, 2, 18);
    assert(!memcmp(screen + 69, "                  ", 18));
    ResetVisualizer(); memset(mix_buf, 128, sizeof mix_buf); AnalyzeVisualizerBuffer(0);
    for(unsigned i = 0; i < 8; ++i) assert(viz_level[i] == 0 && viz_peak[i] == 0);
    for(unsigned i = 0; i < 262; ++i) mix_buf[262 + i] = (i & 8) ? 0 : 255;
    AnalyzeVisualizerBuffer(262);
    for(unsigned i = 0; i < 8; ++i) assert(viz_level[i] > 0 && viz_peak[i] >= viz_level[i]);
    for(unsigned i = 0; i < 4; ++i) DrawVisualizer();
    for(unsigned i = 0; i < 8; ++i) assert(viz_last_level[i] == viz_level[i]);
    for(unsigned i = 0; i < 80; ++i) DecayVisualizer();
    for(unsigned i = 0; i < 8; ++i) assert(viz_level[i] == 0 && viz_peak[i] == 0);
    for(unsigned i = 512; i < sizeof ram_tiles; ++i) assert(ram_tiles[i] == 0x72);
    puts("PASS: bounded title scroll, timer isolation, both audio banks, peaks, decay, cursor tiles");
}
