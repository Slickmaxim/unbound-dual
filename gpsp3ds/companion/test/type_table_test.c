// The English Unbound build must use the same 24-type numbering as the
// localised ones: retail's 412-species table leaves Fairy and later species blank.
#include "../vendor/pd_unbound_profile.h"
#include "../vendor/pd_tables.h"
#include "../vendor/pd_game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct pd_config cfg;
static struct pd_text text;
static struct pd_game game;

// The companion library links the RAM adapter; these are its external buffers.
unsigned char ewram[512 * 1024], iwram[64 * 1024];
unsigned char* memory_map_read[8192];

extern uint32_t ui_type_color(int type);

int main(void) {
    cfg.text = &text;
    pd_unbound_en_text(&text);
    game.cfg = &cfg;

    assert(pd_type_count(&game) == 24);
    assert(!strcmp(pd_type_name(&game, 0), "Normal"));
    assert(!strcmp(pd_type_name(&game, 9), "???"));
    assert(!strcmp(pd_type_name(&game, 23), "Fairy"));
    assert(pd_type_name(&game, 18)[0] == 0);   // the unused slots stay empty
    assert(ui_type_color(23) == 0xEE99AC);
    assert(ui_type_color(18) != 0xEE99AC);

    int t1, t2;
    pd_species_type_pair(&game, 122, &t1, &t2);   // the Gardevoir line
    assert(t1 == 14 && t2 == 23);
    assert(!strcmp(pd_type_name(&game, t2), "Fairy"));

    // Dragon has no effect on Fairy; Fairy hits Dragon for double.
    assert(pd_type_multiplier_pct(&game, 16, 23, PD_TYPE_NONE) == 0);
    assert(pd_type_multiplier_pct(&game, 23, 16, PD_TYPE_NONE) == 200);
    // A retail matchup is unchanged.
    assert(pd_type_multiplier_pct(&game, 10, 12, PD_TYPE_NONE) == 200);   // Fire -> Grass

    puts("English Unbound types: 24 names, Fairy badges, shared species table PASS");
    return 0;
}
