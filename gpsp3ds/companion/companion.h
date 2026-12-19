#ifndef UNBOUND_DUAL_COMPANION_H
#define UNBOUND_DUAL_COMPANION_H
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
typedef bool (*cp_read_fn)(void*,uint32_t,void*,size_t);
// All interfaces are read-only. ROM span storage belongs to the adapter.
bool companion_load(const uint8_t header[192], size_t rom_size,
                    cp_read_fn read, const uint8_t* (*span)(void*,uint32_t,size_t), void *ctx);
void companion_close(void);
/* Theme: 0 light, 1 dark, 2 Hyperspace, 3 Shadow (2/3 are dark looks). */
void companion_options(int theme,bool smooth);
int companion_theme(void);
void companion_cache_directory(const char *directory);
const char *companion_cache_status(void);
bool companion_supported(void);
struct pd_game;
const char *cp_cube_label(const struct pd_game *game);
const char *companion_error(void);
// RAM polling is independent of the Bag scroll redraw timer.
bool companion_update(uint64_t now_us);
void companion_draw(uint16_t *rgb565);
// Update just the list of a previously painted Bag in the same canvas.
bool companion_draw_bag_scroll(uint16_t *rgb565,int rect[4]);
// Touch phases: 0 down, 1 held, 2 release. Return true for native MENU.
bool companion_touch(int phase,int x,int y);
void companion_invalidate(void);
bool companion_bag_open(void);
bool companion_dashboard_open(void);
void companion_dashboard_battery(int level, bool charging);
void companion_dashboard_clock(int hour,int minute);
unsigned companion_interval_ms(void);
void companion_feedback(unsigned elapsed_us);
size_t companion_memory(void);
struct companion_guest {
    bool (*idle)(void);
    bool (*begin)(void);
    bool (*call)(uint32_t, const uint32_t[4], uint32_t*, bool);
    void (*end)(bool);
    bool (*call_stack)(uint32_t, const uint32_t[7], uint32_t*);
    bool (*write)(uint32_t, uint32_t, unsigned);
};
void companion_item_bind(const struct companion_guest* guest);
enum cube_key { CUBE_NO_KEY, CUBE_CONFIRM, CUBE_UP, CUBE_DOWN, CUBE_LEFT, CUBE_RIGHT };
enum cube_key companion_battle_cube_tick(bool manual_input);
bool companion_item_tick(void);
void companion_item_at_wait(void);
void companion_item_cancel(void);
#endif
