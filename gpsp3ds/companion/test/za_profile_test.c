// The Z-A Megas build must keep its own expanded species, item and move tables:
// the profile is selected by the exact SHA-1, never by file name or header.
// GPL-3.0.
#include "../vendor/pd_unbound_profile.h"
#include "../vendor/pd_tables.h"
#include "../vendor/pd_game.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

// The companion library links the RAM adapter; these are its external buffers.
unsigned char ewram[512 * 1024], iwram[64 * 1024];
unsigned char* memory_map_read[8192];

extern const struct pd_text pd_text_unbound_za;

static struct pd_config cfg;
static struct pd_game game;

int main(void) {
    const struct pd_unbound_profile* profile = pd_unbound_profile("5a4354488753896608125d4dbdaa33451b1fbeb7");
    assert(profile);
    assert(profile->language == 'E');
    assert(profile->text == &pd_text_unbound_za);
    assert(!strcmp(profile->label, "Unbound Z-A Megas (English)"));

    // Live table pointers of the Z-A patch (the legacy tables are left behind).
    assert(profile->itemDescs == 0x095FBC90);
    assert(profile->speciesInfo == 0x0963BC90);
    assert(profile->speciesToNational == 0x09FF7C70);
    assert(profile->frontPics == 0x09FE6C64);
    assert(profile->palettes == 0x09FEBE84);
    assert(profile->learnsets == 0x09FF10A4);
    assert(profile->monIconTable == 0x09FF252C);
    assert(profile->itemIconTable == 0x096040BC);

    // The exact first five graphics CRCs; Z-A reuses the shared party art.
    assert(profile->normalFontCRC == 0x4EEA4916);
    assert(profile->normalWidthsCRC == 0xC3CEC263);
    assert(profile->smallFontCRC == 0xEAEF5632);
    assert(profile->statusGfxCRC == 0xA431E0C0);
    assert(profile->partyGfxCRC == 0);

    // The expanded tables: 1314 species, 767 items and the 24-type numbering.
    assert(pd_text_unbound_za.speciesCount == 1314);
    assert(pd_text_unbound_za.itemsCount == 767);
    assert(pd_text_unbound_za.movesCount == 923);
    assert(!strcmp(pd_text_unbound_za.species[1], "Bulbasaur"));
    assert(!strcmp(pd_text_unbound_za.items[729], "Dragoninite"));
    assert(!strcmp(pd_text_unbound_za.items[764], "Crabominite"));
    assert(!strcmp(pd_text_unbound_za.mapsecs[0x59], "Bellin Town"));
    assert(pd_text_unbound_za.typeNamesCount == 24);
    assert(!strcmp(pd_text_unbound_za.typeNames[23], "Fairy"));
    // The ROM keeps a stale "Fight" in slot 18, but no species or move uses it;
    // the generator blanks it so the summary cannot list a phantom matchup.
    assert(!strcmp(pd_text_unbound_za.typeNames[18], ""));

    cfg.text = &pd_text_unbound_za;
    game.cfg = &cfg;
    assert(pd_type_count(&game) == 24);
    assert(pd_type_multiplier_pct(&game, 16, 23, PD_TYPE_NONE) == 0);    // Dragon -> Fairy
    assert(pd_type_multiplier_pct(&game, 23, 16, PD_TYPE_NONE) == 200);  // Fairy -> Dragon
    assert(pd_type_multiplier_pct(&game, 10, 12, PD_TYPE_NONE) == 200);  // Fire -> Grass

    puts("Unbound Z-A Megas: SHA-1, live tables, 1314 species and 24 types PASS");
    return 0;
}
