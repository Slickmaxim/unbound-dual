// Integration check for the German Unbound port: the profile's map name table,
// the region map rebuilt from that exact ROM, and the strings the bottom screen
// shows. Needs the user's own ROM; nothing from it is bundled. GPL-3.0.
#include "../companion.c"
#include "../adapter.h"
#include "../localization.h"
#include "../vendor/pd_map.h"
#include "../vendor/pd_tables.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

unsigned char ewram[512 * 1024], iwram[64 * 1024];
unsigned char* memory_map_read[8192];

static uint16_t frame[320 * 240];

static void ram(const char* root, const char* fixture, const char* name, void* out, size_t len) {
    char path[1200];
    snprintf(path, sizeof path, "%s/%s/%s.bin", root, fixture, name);
    FILE* f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "missing %s\n", path); exit(1); }
    assert(fread(out, 1, len, f) == len);
    fclose(f);
}

static void screenshot(const char* dir, const char* name) {
    char path[1200];
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE* f = fopen(path, "wb");
    assert(f);
    fprintf(f, "P6\n320 240\n255\n");
    for (int i = 0; i < 320 * 240; i++) {
        unsigned rgb = frame[i];
        unsigned char px[3] = {((rgb >> 11) & 31) * 255 / 31, ((rgb >> 5) & 63) * 255 / 63, (rgb & 31) * 255 / 31};
        fwrite(px, 1, 3, f);
    }
    fclose(f);
}

int main(int argc, char** argv) {
    assert(argc == 4);
    ram(argv[2], "unbound", "ewram", ewram, 262144);
    ram(argv[2], "unbound", "iwram", iwram + 32768, 32768);
    companion_cache_directory(argv[3]);
    assert(cp_adapter_open(argv[1]));
    assert(companion_supported());

    // Model resident emulator ROM pages, without involving paging or the JIT.
    FILE* rf = fopen(argv[1], "rb");
    assert(rf);
    unsigned char* image = malloc(32u * 1024u * 1024u);
    assert(image);
    assert(fread(image, 1, 32u * 1024u * 1024u, rf) == 32u * 1024u * 1024u);
    fclose(rf);
    for (unsigned i = 0; i < 1024; i++) memory_map_read[4096 + i] = image + i * 32768;

    assert(S);
    assert(!strcmp(S->game.sha1, "24cd4082d89760d02e3563c1c3bc9704b7a80dbf"));
    assert(S->game.language == 'D');
    const struct pd_unbound_profile* profile = pd_unbound_profile(S->game.sha1);
    assert(profile && profile->mapsecsTable == 0x083f1CAC);

    // The port moved InitRegionMap's literal but kept the table: the map must
    // still rebuild from the ROM (before the fix it reported NO MAP).
    const struct pd_map_art* map = pd_map_art(&S->game);
    assert(map && map->ok && map->pages > 0);
    assert(map->w == PD_MAP_W && map->h == PD_MAP_H);

    // The port's German font replaced the English glyphs; the profile's CRCs
    // must recover it, or the party screen loses its text and backdrop palette.
    assert(pd_romart_blob(&S->game, PD_FR_FONT_NORMAL));
    assert(pd_romart_blob(&S->game, PD_FR_FONT_SMALL));
    assert(pd_romart_party_ready(&S->game));

    struct pd_snapshot snap;
    memset(&snap, 0, sizeof snap);
    S->snap = snap;
    assert(companion_update(1));

    char name[80];
    assert(!strcmp(pd_mapsec_name(&S->game, 0x59), "Bellinburg"));
    assert(!strcmp(pd_mapsec_name(&S->game, 0xB1), "EISFALLHÖHLE"));
    assert(!strcmp(pd_species_name(&S->game, 1, name, sizeof name), "Bisasam"));
    assert(!strcmp(pd_type_name(&S->game, 23), "Fee"));

    ud_language_set(UD_GERMAN);
    assert(!strcmp(ud_tr("MAP"), "KARTE"));
    S->ui.tab = PD_TAB_MAP;
    S->ui.mapPage = -1;
    S->dirty = true;
    companion_draw(frame);
    screenshot(argv[3], "german-map");

    // The map stays available on a warm ROM read (the second open reuses it).
    cp_adapter_close();
    assert(cp_adapter_open(argv[1]));
    assert(pd_map_art(&S->game));
    S->dirty = true;
    companion_draw(frame);

    puts("German Unbound ROM: profile map table, rebuilt region map, German mapsecs PASS");
    return 0;
}
