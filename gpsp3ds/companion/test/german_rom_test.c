// The German Unbound port: its exact ROM profile, German names decoded from the
// game's charset, and the glyphs the bottom screen needs for them. GPL-3.0.
#include "../vendor/pd_unbound_profile.h"
#include "../vendor/pd_tables.h"
#include "../vendor/pd_game.h"
#include "../vendor/pd_font.h"
#include "../vendor/pd_snapshot.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

extern const struct pd_text pd_text_unbound_de;

// The companion library links the RAM adapter; these are its external buffers.
unsigned char ewram[512 * 1024], iwram[64 * 1024];
unsigned char* memory_map_read[8192];

static struct pd_config cfg;
static struct pd_game game;

static void check_char(const uint8_t* src, size_t len, const char* expected) {
    char out[64];
    pd_gen3_text_for(NULL, src, len, out, sizeof out);
    if (strcmp(out, expected)) {
        fprintf(stderr, "decoded '%s', expected '%s'\n", out, expected);
        assert(0);
    }
}

int main(void) {
    const struct pd_unbound_profile* profile = pd_unbound_profile("24cd4082d89760d02e3563c1c3bc9704b7a80dbf");
    assert(profile);
    assert(profile->language == 'D');
    assert(profile->text == &pd_text_unbound_de);
    assert(profile->itemDescs == 0x08876200 && profile->speciesInfo == 0x099E0C9C);
    // The German port patched the code around InitRegionMap and moved the
    // pointer's literal pool; the profile points at the unchanged name table.
    assert(profile->mapsecsTable == 0x083f1CAC);
    // Its font/status/party graphics were replaced too, and the exact-offset
    // CRCs only apply to the Russian build, so the German profile carries none.
    // Its fonts and party backdrop sit at the stock addresses but carry the
    // German graphics, so their CRCs differ from the English fingerprints; the
    // status art is still found by fingerprint.
    assert(profile->normalFontCRC == 0x28F5BD03 && profile->smallFontCRC == 0xD5606BB7);
    assert(profile->normalWidthsCRC == 0xC3CEC263 && profile->partyGfxCRC == 0x41B3DA66);
    assert(profile->statusGfxCRC == 0);

    // The generated tables hold the German strings, including "Fee" and the
    // 24-type numbering the party screen reads.
    assert(!strcmp(pd_text_unbound_de.species[1], "Bisasam"));
    assert(!strcmp(pd_text_unbound_de.items[13], "Trank"));
    assert(!strcmp(pd_text_unbound_de.typeNames[23], "Fee"));
    assert(pd_text_unbound_de.typeNamesCount == 24);

    cfg.text = &pd_text_unbound_de;
    cfg.probeCategory = "Samen";
    game.cfg = &cfg;
    assert(pd_type_count(&game) == 24);
    assert(!strcmp(pd_type_name(&game, 23), "Fee"));
    assert(pd_type_multiplier_pct(&game, 16, 23, PD_TYPE_NONE) == 0);   // Dragon -> Fairy

    // 0xF1-0xF6 are the German letters in the Unbound charset; 0x15 is ß.
    check_char((const uint8_t[]){0xC5, 0xF4, 0xDA, 0xD9, 0xE6, 0xFF}, 6, "Käfer");
    check_char((const uint8_t[]){0xBF, 0xC3, 0xCD, 0xC0, 0xBB, 0xC6, 0xC6, 0xC2, 0xF2, 0xC2, 0xC6, 0xBF, 0xFF}, 13,
               "EISFALLHÖHLE");
    check_char((const uint8_t[]){0xCD, 0xE8, 0xE6, 0xD5, 0x15, 0xD9, 0xFF}, 7, "Straße");

    // Every letter of the German interface and ROM names must have ink.
    static const uint32_t german[] = {0x00C4, 0x00D6, 0x00DC, 0x00E4, 0x00F6, 0x00FC, 0x00DF};
    for (unsigned i = 0; i < sizeof german / sizeof *german; i++) {
        const struct pd_glyph* glyph = pd_font_glyph(german[i]);
        assert(glyph->codepoint == german[i] && glyph->advance > 0);
        unsigned ink = 0;
        for (int y = 0; y < PD_FONT_HEIGHT; y++) ink |= glyph->rows[y];
        assert(ink);
    }

    puts("German Unbound: profile, map name table, 24 types, umlauts and ß glyphs PASS");
    return 0;
}
