#include "battle_cube.h"
#include "vendor/pd_game.h"
#include "vendor/pd_romart.h"
#include "vendor/pd_snapshot.h"
#include "vendor/pd_tables.h"
#include <string.h>

// Unbound's FireRed battle Cube and Berry Pouch. Navigation sends ordinary
// GBA keys after observing the native tasks. The game owns effect and inventory.
enum {
    BATTLE_MAIN = 0x08011101, BAG_MAIN = 0x08107ee1, BERRY_MAIN = 0x0813ce01,
    BAG_LIST = 0x08108f0d, BAG_CONTEXT = 0x08109be5, BAG_OPEN_ANIMATION = 0x08108cfd,
    BERRY_LIST = 0x0813da69, BERRY_CONTEXT = 0x0813dda1, LIST_TASK = 0x08106ecd,
    TASKS = 0x03005090, TASK_BYTES = 40, TASK_COUNT = 16,
    PALETTE_FADE = 0x02037abf, BAG_STATE = 0x0203acfc, ITEM_SELECTED = 0x0203ad30,
    BAG_CONTEXT_OPTIONS = 0x0203ad24, BAG_USE_OPTIONS = 0x08452f30,
    BERRY_CASE_OPTIONS = 0x0203ad20, BERRY_CASE = 365, BATTLE_LOCATION = 5,
    ITEMS = 0, KEY_ITEMS = 1, BALLS = 2, BERRIES = 4, MAX_ROWS = 451,
    NAVIGATION_TIMEOUT = 1800, INPUT_TIMEOUT = 150,
    LINK_OR_TUTORIAL = 0x00010022, TRAINER = 0x08, SAFARI = 0x80
};

bool battle_cube_verified(const struct pd_game *g)
{
    static const struct { uint32_t address, crc; } checks[] = {
        { BATTLE_MAIN - 1, 0xd0186952 }, { 0x0802e438, 0xe22fb727 },
        { 0x089f8174, 0x282b895d }, { 0x0803073c, 0x5669591d },
        { BAG_MAIN - 1, 0xa2a72fe6 }, { BAG_LIST - 1, 0x72ce580b },
        { BAG_CONTEXT - 1, 0x3f0b8f0c }, { BERRY_MAIN - 1, 0x3a9f1caf },
        { BERRY_LIST - 1, 0x7d96c7e9 }, { BERRY_CONTEXT - 1, 0xca33da32 },
        { LIST_TASK - 1, 0xb8de6d1e },
    };
    uint8_t bytes[32];
    const struct pd_config *cfg = g->cfg;
    if (!cfg || !cfg->text || !cfg->itemDescs || cfg->itemDescs->stride != 44 || cfg->bagCount != 5 ||
        cfg->gMain != 0x030030f0 || cfg->actionCursor != 0x02023ff8 ||
        cfg->battlerControllerFuncs != 0x03004fe0 ||
        cfg->handleInputChooseAction != 0x0802e438 || cfg->completeWhenChoseItem != 0x0803073c)
        return false;
    for (unsigned i = 0; i < sizeof(checks) / sizeof(*checks); ++i) {
        if (!pd_rom_read(g, checks[i].address, bytes, sizeof(bytes)) ||
            pd_crc32(bytes, sizeof(bytes)) != checks[i].crc)
            return false;
    }
    return true;
}

bool battle_cube_item(const struct pd_game *g, int item, uint8_t *pocket)
{
    uint8_t record[40];
    uint32_t use;
    const struct pd_item_descs *table = g->cfg->itemDescs;
    if (item <= 0 || item >= g->cfg->text->itemsCount ||
        !pd_rom_read(g, table->base + 44u * item, record, sizeof(record)) ||
        (record[14] | record[15] << 8) != item || !record[32])
        return false;
    memcpy(&use, record + 36, sizeof(use));
    if (use < 0x08000001 || use >= 0x0a000000 || !(use & 1))
        return false;
    switch (record[26]) {
    case ITEMS + 1: case BALLS + 1: case BERRIES + 1:
        *pocket = record[26] - 1;
        return true;
    default:
        return false;
    }
}

const char *battle_cube_start(struct battle_cube *cube, const struct pd_game *g, int item,
                       cp_read_fn read, void *ctx)
{
    uint8_t pocket;
    uint32_t main, flags;
    int battler;
    if (!battle_cube_item(g, item, &pocket) ||
        !read(ctx, g->cfg->gMain + 4, &main, sizeof(main)) || main != BATTLE_MAIN ||
        !read(ctx, g->cfg->battleTypeFlags, &flags, sizeof(flags)) || (flags & (LINK_OR_TUTORIAL | SAFARI)) ||
        pd_battle_state_read(g->cfg, read, ctx, &battler) != PD_BATTLE_ACTION)
        return "Choose an item when battle commands are open.";
    if (pocket == BALLS && (flags & TRAINER))
        return "Poké Balls can only be used in wild battles.";
    *cube = (struct battle_cube){.result = CUBE_RUNNING, .battler = battler,
                                 .item = item, .pocket = pocket};
    return NULL;
}

static enum cube_key stop(struct battle_cube *cube)
{
    cube->result = CUBE_INTERRUPTED;
    return CUBE_NO_KEY;
}

static enum cube_key pulse(struct battle_cube *cube, enum cube_key key)
{
    cube->release = 2;
    cube->waiting = 0;
    return key;
}

static bool task_read(cp_read_fn read, void *ctx, uint32_t function, uint8_t data[TASK_BYTES])
{
    for (unsigned i = 0; i < TASK_COUNT; ++i) {
        if (read(ctx, TASKS + TASK_BYTES * i, data, TASK_BYTES) &&
            data[4] && !memcmp(data, &function, sizeof(function)))
            return true;
    }
    return false;
}

static enum cube_key pick_row(struct battle_cube *cube, const struct pd_game *g,
                              cp_read_fn read, void *ctx, unsigned pocket, unsigned item,
                              const uint8_t task[TASK_BYTES])
{
    uint8_t list[TASK_BYTES];
    unsigned list_task = task[8];
    uint32_t function, entries, slots, index;
    uint16_t capacity, rows;
    if (list_task >= TASK_COUNT ||
        !read(ctx, TASKS + list_task * TASK_BYTES, list, sizeof(list)) || !list[4])
        return stop(cube);
    memcpy(&function, list, 4);
    memcpy(&entries, list + 8, 4);
    memcpy(&rows, list + 20, 2);
    unsigned selected = (list[32] | list[33] << 8) + (list[34] | list[35] << 8);
    uint32_t bag = g->cfg->bagPockets + pocket * 8;
    if (function != LIST_TASK || rows < 2 || rows > MAX_ROWS || selected >= rows ||
        !read(ctx, bag, &slots, 4) || !read(ctx, bag + 4, &capacity, 2) ||
        capacity < rows - 1 || capacity >= MAX_ROWS ||
        slots < 0x02000000 || slots > 0x02040000u - capacity * 4u ||
        entries < 0x02000000 || entries > 0x02040000u - rows * 8u)
        return stop(cube);
    // The active list's entries encode the physical slot, i.e. the list's
    // ordering stays correct even after a native sort.
    for (unsigned row = 0; row + 1 < rows; ++row) {
        uint16_t id;
        if (!read(ctx, entries + row * 8 + 4, &index, 4) || index >= capacity ||
            !read(ctx, slots + index * 4, &id, 2))
            return stop(cube);
        if (id == item) {
            if (row != selected)
                return pulse(cube, row < selected ? CUBE_UP : CUBE_DOWN);
            cube->step = cube->step == CUBE_BERRY ? CUBE_BERRY_CONTEXT : CUBE_CONTEXT;
            return pulse(cube, CUBE_CONFIRM);
        }
    }
    return stop(cube);
}

enum cube_key battle_cube_tick(struct battle_cube *cube, const struct pd_game *g,
                               cp_read_fn read, void *ctx)
{
    uint32_t main, controller;
    uint8_t fading, flags, task[TASK_BYTES];
    const struct pd_config *cfg = g->cfg;
    if (cube->result != CUBE_RUNNING)
        return CUBE_NO_KEY;
    if (++cube->frames > NAVIGATION_TIMEOUT || ++cube->waiting > INPUT_TIMEOUT ||
        !read(ctx, cfg->gMain + cfg->inBattleOff, &flags, 1) || !(flags & 2) ||
        !read(ctx, cfg->gMain + 4, &main, 4) ||
        !read(ctx, cfg->battlerControllerFuncs + cube->battler * 4, &controller, 4) ||
        !read(ctx, PALETTE_FADE, &fading, 1))
        return stop(cube);
    if (cube->release) {
        --cube->release;
        return CUBE_NO_KEY;
    }
    if (cube->step == CUBE_ACTION) {
        uint8_t cursor;
        if (main != BATTLE_MAIN || controller != (cfg->handleInputChooseAction | 1) ||
            !read(ctx, cfg->actionCursor + cube->battler, &cursor, 1) || cursor > 3)
            return stop(cube);
        if (cursor == 1) {
            cube->step = CUBE_BAG;
            return pulse(cube, CUBE_CONFIRM);
        }
        return pulse(cube, cursor == 0 ? CUBE_RIGHT : CUBE_UP);
    }
    // The engine changes controllers while the bag opens. If native battle
    // rules reject opening it, leave the game at its own message.
    if (main == BATTLE_MAIN)
        return cube->step == CUBE_BAG && cube->waiting < 100 ? CUBE_NO_KEY : stop(cube);
    if (controller != (cfg->completeWhenChoseItem | 1))
        return stop(cube);
    if (fading & 0x80)
        return CUBE_NO_KEY;

    bool berry = cube->step >= CUBE_BERRY;
    if (main != (berry ? BERRY_MAIN : BAG_MAIN))
        return CUBE_NO_KEY;
    uint8_t location = 0;
    if (!read(ctx, BAG_STATE + 4, &location, 1) || location != BATTLE_LOCATION)
        return stop(cube);

    unsigned pocket = cube->pocket == BERRIES && !berry ? KEY_ITEMS : cube->pocket;
    unsigned item = cube->pocket == BERRIES && !berry ? BERRY_CASE : cube->item;
    if (!berry && task_read(read, ctx, BAG_OPEN_ANIMATION, task))
        return CUBE_NO_KEY;
    if (task_read(read, ctx, berry ? BERRY_LIST : BAG_LIST, task)) {
        uint16_t current;
        cube->step = berry ? CUBE_BERRY : CUBE_BAG;
        if (!berry) {
            if (!read(ctx, BAG_STATE + 6, &current, 2) || current > BALLS)
                return stop(cube);
            if (current != pocket)
                return pulse(cube, current < pocket ? CUBE_RIGHT : CUBE_LEFT);
        }
        return pick_row(cube, g, read, ctx, pocket, item, task);
    }

    uint16_t chosen;
    if ((cube->step != CUBE_CONTEXT && cube->step != CUBE_BERRY_CONTEXT) ||
        !task_read(read, ctx, berry ? BERRY_CONTEXT : BAG_CONTEXT, task))
        return CUBE_NO_KEY;
    if (!read(ctx, ITEM_SELECTED, &chosen, 2) || chosen != item)
        return stop(cube);
    if (!berry) {
        uint32_t options;
        if (!read(ctx, BAG_CONTEXT_OPTIONS, &options, 4) ||
            options != (item == BERRY_CASE ? BERRY_CASE_OPTIONS : BAG_USE_OPTIONS))
            return stop(cube);
    }
    if (item == BERRY_CASE && !berry)
        cube->step = CUBE_BERRY;
    else
        cube->result = CUBE_HANDOFF;
    return pulse(cube, CUBE_CONFIRM);
}
