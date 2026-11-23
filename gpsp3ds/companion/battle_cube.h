#ifndef UNBOUND_DUAL_BATTLE_CUBE_H
#define UNBOUND_DUAL_BATTLE_CUBE_H

#include "companion.h"

enum cube_step { CUBE_ACTION, CUBE_BAG, CUBE_CONTEXT, CUBE_BERRY, CUBE_BERRY_CONTEXT };
enum cube_result { CUBE_IDLE, CUBE_RUNNING, CUBE_HANDOFF, CUBE_INTERRUPTED };

struct battle_cube {
    enum cube_step step;
    enum cube_result result;
    unsigned frames, waiting, release, battler;
    uint16_t item;
    uint8_t pocket;
};

bool battle_cube_verified(const struct pd_game *);
bool battle_cube_item(const struct pd_game *, int item, uint8_t *pocket);
const char *battle_cube_start(struct battle_cube *, const struct pd_game *, int item, cp_read_fn, void *);
enum cube_key battle_cube_tick(struct battle_cube *, const struct pd_game *, cp_read_fn, void *);

#endif
