#ifndef UD_DASHBOARD_H
#define UD_DASHBOARD_H

#include "vendor/pd_ui_internal.h"

enum {
    CP_HIT_PARTY = 9000, CP_HIT_CUBE, CP_HIT_MAP, CP_HIT_INFO, CP_HIT_MENU,
    CP_HIT_HOME, CP_HIT_DEX
};

/* Theme: 0 light, 1 dark, 2 Hyperspace, 3 Shadow. */
void cp_dashboard_palette(int theme);
void cp_dashboard_draw(struct pd_ui *, struct pd_canvas *, const struct pd_game *,
                       const struct pd_snapshot *);
void cp_cube_draw(struct pd_ui *, struct pd_canvas *, const struct pd_game *,
                  const struct pd_snapshot *, const struct pd_host_info *);
void cp_dashboard_nav(struct pd_ui *, struct pd_canvas *, const struct pd_game *);
void cp_dex_draw(struct pd_ui *, struct pd_canvas *, const struct pd_game *,
                 const struct pd_snapshot *);
bool cp_dex_touch(struct pd_ui *, int id);

#endif
