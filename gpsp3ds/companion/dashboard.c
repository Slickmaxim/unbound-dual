#include "dashboard.h"
#include "companion.h"
#include "vendor/pd_dex.h"
#include "vendor/pd_icon.h"
#include "vendor/pd_map.h"
#include "vendor/pd_tables.h"

#include <stdio.h>
#include <string.h>

#include "localization.h"

// This screen's palette per theme (cp_dashboard_palette, applied by
// cp_ui_draw from the companion theme setting): 0 light (mirrors the Bag's
// light palette), 1 the original dark navy the golden shots were taken
// with, 2 Hyperspace (Hoopa's violet cosmos) and 3 Shadow (plum). The map
// panel, the logo ball, the HP bar track and the charge colours stay
// literal: they read the same on every ground.
static uint32_t BACKGROUND, INK, MUTED, PANEL, RIM, EDGE, BUTTON, BUTTON_LOW,
                HEADPANEL, CUBEHEAD, SLOTPANEL, SLOTLINE, BUTTON_DOWN, DIVIDER;
static int dash_theme_val;
enum { DEX_ROWS = 6 };

void cp_dashboard_palette(int theme)
{
    dash_theme_val = theme;
    if (theme == 1) {
        BACKGROUND = 0x10192e; INK = 0xe7edf9; MUTED = 0xb0bdd5;
        PANEL = 0x28354e; RIM = 0x596988; EDGE = 0x8b99b4;
        BUTTON = 0x334766; BUTTON_LOW = 0x27364f;
        HEADPANEL = 0x1b2740; CUBEHEAD = 0x233450;
        SLOTPANEL = 0x303c56; SLOTLINE = 0x455571;
        BUTTON_DOWN = 0x495f86; DIVIDER = 0x334766;
    } else if (theme == 2) {
        BACKGROUND = 0x17102b; INK = 0xf2ecff; MUTED = 0xb3a6d9;
        PANEL = 0x2a1e52; RIM = 0x6b5ca5; EDGE = 0x7a68b8;
        BUTTON = 0x3b2c72; BUTTON_LOW = 0x2c2057;
        HEADPANEL = 0x221743; CUBEHEAD = 0x221743;
        SLOTPANEL = 0x2e2260; SLOTLINE = 0x4a3a85;
        BUTTON_DOWN = 0x55439a; DIVIDER = 0x4a3a85;
    } else if (theme == 3) {
        BACKGROUND = 0x160a1a; INK = 0xf7eaff; MUTED = 0xc49ad4;
        PANEL = 0x2a1230; RIM = 0x8a4d9e; EDGE = 0x9a5cb0;
        BUTTON = 0x3a1a42; BUTTON_LOW = 0x331839;
        HEADPANEL = 0x1f0d26; CUBEHEAD = 0x1f0d26;
        SLOTPANEL = 0x381a40; SLOTLINE = 0x55256a;
        BUTTON_DOWN = 0x5c2a72; DIVIDER = 0x55256a;
    } else {
        BACKGROUND = 0xecf3fb; INK = 0x182944; MUTED = 0x5a6b84;
        PANEL = 0xd7e3f2; RIM = 0x8fa3bf; EDGE = 0x7085a4;
        BUTTON = 0xb8cde8; BUTTON_LOW = 0x9db8dc;
        HEADPANEL = 0xdbe6f5; CUBEHEAD = 0xdbe6f5;
        SLOTPANEL = 0xffffff; SLOTLINE = 0xc7d6ea;
        BUTTON_DOWN = 0x7d99bd; DIVIDER = 0xb9c9de;
    }
}

static void panel(struct pd_canvas *c, int x, int y, int w, int h, uint32_t fill)
{
    pd_round_rect(c, x, y, w, h, 6, RIM);
    pd_round_rect(c, x+1, y+1, w-2, h-2, 5, fill);
}

static void tile_face(struct pd_canvas *c, int x, int y, int w, int h, bool down)
{
    pd_round_rect(c, x, y, w, h, 6, down ? INK : EDGE);
    pd_two_tone(c, x+1, y+1, w-2, h-2, 5, down ? BUTTON_DOWN : BUTTON, BUTTON_LOW, 1);
}

static void button(struct pd_ui *ui, struct pd_canvas *c, int x, int y, int w, int h,
                   const char *label, const struct pd_art *art, const struct pd_mono *icon, int id)
{
    tile_face(c,x,y,w,h,ui->pressedId == id);
    int left = x + 6;
    if (id == CP_HIT_HOME) {
        int group = pd_text_width(label) + (icon ? icon->w+5 : 0);
        if (group < w-12) left=x+(w-group)/2;
    }
    if (art) {
        ui_art(c, art, left, y+(h-art->h)/2, 1);
        left += art->w + 5;
    }
    if (icon) {
        ui_mono(c, icon, left, y+(h-icon->h)/2, 1, INK);
        left += icon->w + 5;
    }
    int width = x+w-left-4;
    int text_width = pd_text_width(label), text_y=pd_text_ink_y(y,h,label);
    if (text_width > width)
        pd_text_narrow(c,left,text_y,label,INK,1,width,text_width);
    else
        pd_text(c,left,text_y,label,INK,BACKGROUND);
    ui_add_hit(ui, x, y, w, h, id);
}

// The header's right side: the ROM name, then the battery mark with its
// percentage (0-100 from mcuHwc, the same number HOME shows; the bar is
// drawn to the same fraction). Red below 40%, like the old level<2 rule.
static void header_right(struct pd_ui *ui, struct pd_canvas *c)
{
    int pct = ui->dashboardBattery;
    if (pct > 100) pct = 100;
    char pct_text[8] = "";
    int pct_w = 0;
    if (pct >= 0) {
        snprintf(pct_text, sizeof(pct_text), "%u%%", (unsigned) pct);
        pct_w = pd_text_width(pct_text);
    }
    pd_text_right(c, pct >= 0 ? 286 - pct_w - 8 : 284, 10, "Unbound (GBA)", MUTED, PD_NO_SHADOW);
    if (pct < 0) return;
    pd_text_right(c, 286, 10, pct_text, MUTED, PD_NO_SHADOW);
    uint32_t charge = pct < 40 ? 0xef7176 : 0x80e879;
    pd_round_rect(c, 289, 11, 20, 12, 3, pct < 40 ? 0xd9989d : 0xb2e7bd);
    pd_round_rect(c, 290, 12, 18, 10, 2, 0x213c34);
    pd_fill(c, 309, 14, 2, 6, MUTED);
    pd_fill(c, 291, 13, (pct * 18 + 50) / 100, 8, charge);
    if (ui->dashboardCharging) {
        static const struct { int y, x0, x1; } bolt[] = {
            {13, 299, 301}, {14, 298, 301}, {15, 297, 300}, {16, 298, 300},
            {17, 297, 299}, {18, 297, 299}, {19, 296, 298}, {20, 296, 297}
        };
        for (size_t i = 0; i < sizeof(bolt) / sizeof(bolt[0]); i++)
            pd_fill(c, bolt[i].x0, bolt[i].y, bolt[i].x1 - bolt[i].x0 + 1, 1, INK);
    }
}

static void header(struct pd_ui *ui, struct pd_canvas *c)
{
    panel(c, 4, 4, 312, 27, HEADPANEL);
    // Pixel version of the concept's red-and-white ball mark.
    pd_round_rect(c, 10, 9, 18, 17, 7, 0x090f1f);
    pd_round_rect(c, 11, 10, 16, 15, 6, 0xf3f5ff);
    pd_clip(c, 11, 10, 16, 7);
    pd_round_rect(c, 11, 10, 16, 15, 6, 0xe65662);
    pd_unclip(c);
    pd_fill(c, 11, 17, 16, 2, 0x172238);
    pd_round_rect(c, 16, 15, 6, 6, 2, 0x172238);
    pd_round_rect(c, 17, 16, 4, 4, 1, INK);
    pd_fill(c,32,26,271,1,DIVIDER);
    pd_text(c, 33, 9, "Unbound Dual", INK, BACKGROUND);

    header_right(ui, c);
}

static void map_preview(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g,
                        const struct pd_snapshot *s)
{
    const int x = 5, y = 37, w = 158, h = 117;
    panel(c, x, y, w, h, 0x245383);
    ui_add_hit(ui, x, y, w, h, CP_HIT_MAP);
    const struct pd_map_art *art = pd_map_art(g);
    if (!art || !art->pages || art->w <= 0 || art->h <= 0) {
        pd_text_fit_center(c,x+6,pd_text_ink_y(y,h,"Map unavailable"),w-12,"Map unavailable",INK,PD_NO_SHADOW);
        return;
    }
    int page = 0, tx = 0, ty = 0;
    bool marker = pd_map_player_tile(g, s, &page, &tx, &ty);
    if (page < 0 || page >= art->pages) {
        page = 0;
        marker = false;
    }
    const int16_t *crop = art->crop[page];
    int left = 0, top = 0, sw = art->w, sh = art->h;
    if (crop[0] >= 0 && crop[1] >= 0 && crop[2] <= sw && crop[3] <= sh &&
        crop[2] > crop[0] && crop[3] > crop[1]) {
        left = crop[0];
        top = crop[1];
        sw = crop[2]-left;
        sh = crop[3]-top;
    }
    int dw = w-6, dh = h-6;
    if (dw*sh > dh*sw) dw = dh*sw/sh;
    else dh = dw*sh/sw;
    if (dw < 1 || dh < 1) return;
    int ox = x+(w-dw)/2, oy = y+(h-dh)/2, step = (sw << 16)/dw;
    for (int row = 0; row < dh; ++row) {
        const uint32_t *src = art->page[page] + (top + row*sh/dh)*art->w + left;
        uint32_t *dst = c->px + (oy+row)*c->w + ox;
        for (int col = 0, u = 0; col < dw; ++col, u += step) dst[col] = src[u >> 16];
    }
    if (marker) {
        int mx = tx*8 + 4-left, my = ty*8 + 4-top;
        if (mx >= 0 && my >= 0 && mx < sw && my < sh) {
            mx = ox + mx*dw/sw;
            my = oy + my*dh/sh;
            pd_round_rect(c, mx-4, my-5, 9, 10, 3, 0xfff0c1);
            pd_round_rect(c, mx-3, my-4, 7, 7, 2, 0xdd5154);
            pd_fill(c, mx-1, my-2, 3, 3, 0xfff0c1);
        }
    }
}

static void slot_hp_bar(struct pd_canvas *c, const struct pd_mon *m, int x, int y)
{
    if (!m->egg && m->maxHp > 0) {
        int hp = m->hp > m->maxHp ? m->maxHp : m->hp;
        int fill = hp > 0 ? (hp*33 + m->maxHp-1)/m->maxHp : 0;
        uint32_t bar = hp*5 <= m->maxHp ? 0xea686c : hp*2 <= m->maxHp ? 0xf2c563 : 0x72da71;
        pd_round_rect(c, x+4, y+33, 35, 7, 2, 0x142132);
        if (fill) pd_round_rect(c, x+5, y+34, fill, 5, 1, bar);
    }
}

static void party_preview(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g,
                          const struct pd_snapshot *s)
{
    panel(c, 169, 37, 146, 117, PANEL);
    ui_add_hit(ui, 169, 37, 146, 117, CP_HIT_PARTY);
    pd_round_rect(c, 175, 42, 10, 11, 2, INK);
    pd_fill(c, 176, 44, 8, 7, PANEL);
    pd_text(c, 189, 39, "PARTY", INK, PD_NO_SHADOW);
    pd_fill(c,175,54,134,1,SLOTLINE);
    for (int i = 0; i < PD_PARTY_SIZE; ++i) {
        int x = 174+i%3*46, y = 57+i/3*46;
        panel(c, x, y, 43, 43, SLOTPANEL);
        if (i >= s->partyCount) continue;
        const struct pd_mon *m = &s->party[i];
        bool fainted = !m->egg && m->hp <= 0;
        pd_clip(c,x+1,y+1,41,31);
        pd_draw_mon_icon_shiny(c, g, m->egg && g->cfg->eggSpecies ? g->cfg->eggSpecies : m->species,
                              m->shiny, x+5, y-1, 1, fainted);
        pd_unclip(c);
        slot_hp_bar(c, m, x, y);
        ui_add_hit(ui, x, y, 43, 43, HIT_SLOT+i);
    }
}

static void dashboard_clock(const struct pd_ui *ui, struct pd_canvas *c)
{
    char time[6] = "--:--";
    if (ui->dashboardMinute >= 0) {
        unsigned hour = (unsigned)ui->dashboardMinute / 60, minute = (unsigned)ui->dashboardMinute % 60;
        time[0] = '0' + hour/10;
        time[1] = '0' + hour%10;
        time[3] = '0' + minute/10;
        time[4] = '0' + minute%10;
    }
    const int gap=7;
    int left=221+(94-PD_ICON_CLOCK.w-gap-pd_text_width(time))/2;
    tile_face(c,221,163,94,31,false);
    ui_mono(c,&PD_ICON_CLOCK,left,163+(31-PD_ICON_CLOCK.h)/2,1,INK);
    pd_text(c,left+PD_ICON_CLOCK.w+gap,pd_text_ink_y(163,31,time),time,INK,BACKGROUND);
}

// The dashboard as last drawn, for a redraw that only the clock, the battery,
// a pressed button or an HP bar changes: everything else on the screen (the
// map, the icons, the panels and labels) is copied instead of drawn again, and
// just those dynamic spots are repainted over the copy. The key covers what
// the copied pixels show - the party (with each mon's fainted flag, which its
// icon shows), the map page and player tile, the game, the language and the
// look; the hits restored are the ones that draw registered.
static uint32_t dash_kept[320 * 240];
static struct pd_hit dash_hits[PD_UI_MAX_HITS];
static int dash_hit_count, dash_pressed = -2;
static uint32_t dash_key;
static bool dash_ok;

static uint32_t dash_hash(uint32_t h, const void* p, size_t n)
{
    const unsigned char* b = p;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

static uint32_t dashboard_key(struct pd_canvas *c, const struct pd_game *g,
                              const struct pd_snapshot *s)
{
    const struct pd_map_art *art = pd_map_art(g);
    int page = 0, tx = 0, ty = 0;
    bool marker = pd_map_player_tile(g, s, &page, &tx, &ty);
    if (!art || !art->pages || page < 0 || page >= art->pages) { page = 0; marker = false; tx = ty = 0; }
    uint32_t h = 2166136261u;
    const void* ptrs[2] = { g, art };
    int ints[10] = { c->w, c->h, s->partyCount, page, tx, ty, marker ? 1 : 0,
                     (int) pd_rom_id(g), (int) ud_language_get(), dash_theme_val };
    h = dash_hash(h, ptrs, sizeof(ptrs));
    h = dash_hash(h, ints, sizeof(ints));
    int n = s->partyCount < PD_PARTY_SIZE ? s->partyCount : PD_PARTY_SIZE;
    if (n < 0) n = 0;
    for (int i = 0; i < n; i++) {
        const struct pd_mon *m = &s->party[i];
        int mon[4] = { m->species, m->egg ? 1 : 0, m->shiny ? 1 : 0, (!m->egg && m->hp <= 0) ? 1 : 0 };
        h = dash_hash(h, mon, sizeof(mon));
    }
    return h;
}

static void dashboard_button_at(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g, int id)
{
    switch (id) {
    case CP_HIT_DEX: button(ui,c,5,163,101,31,"POKéDEX",&PD_TAB_ART[1],NULL,id); break;
    case CP_HIT_CUBE: button(ui,c,112,163,103,31,cp_cube_label(g),&PD_TAB_ART[3],NULL,id); break;
    case CP_HIT_MAP: button(ui,c,5,201,101,32,"MAP",&PD_TAB_ART[2],NULL,id); break;
    case CP_HIT_MENU: button(ui,c,112,201,115,32,"SETTINGS",NULL,&PD_ICON_GEAR,id); break;
    case CP_HIT_INFO: button(ui,c,233,201,82,32,"INFO",NULL,&PD_ICON_INFO,id); break;
    default: break;
    }
}

static void dashboard_repaint_dynamic(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g,
                                      const struct pd_snapshot *s)
{
    pd_fill(c, 240, 8, 72, 17, HEADPANEL);   /* the old ROM name, percent and battery mark */
    header_right(ui, c);
    dashboard_clock(ui, c);                  /* redraws its whole tile */
    int n = s->partyCount < PD_PARTY_SIZE ? s->partyCount : PD_PARTY_SIZE;
    if (n < 0) n = 0;
    for (int i = 0; i < n; i++) {
        int x = 174 + i % 3 * 46, y = 57 + i / 3 * 46;
        pd_fill(c, x+4, y+33, 35, 7, SLOTPANEL);   /* the slot panel under the bar */
        slot_hp_bar(c, &s->party[i], x, y);
    }
    int saved = ui->hitCount;   /* button() re-registers its hit; the restored set already has it */
    dashboard_button_at(ui, c, g, ui->pressedId);
    if (dash_pressed != ui->pressedId) dashboard_button_at(ui, c, g, dash_pressed);
    ui->hitCount = saved;
    dash_pressed = ui->pressedId;
}

void cp_dashboard_draw(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g,
                       const struct pd_snapshot *s)
{
    bool cacheable = c->w >= 1 && c->h >= 1 && c->w <= 320 && c->h <= 240;
    uint32_t key = cacheable ? dashboard_key(c, g, s) : 0;
    if (cacheable && dash_ok && key == dash_key) {
        memcpy(c->px, dash_kept, (size_t) c->w * c->h * sizeof(uint32_t));
        memcpy(ui->hits, dash_hits, sizeof(dash_hits[0]) * (size_t) dash_hit_count);
        ui->hitCount = dash_hit_count;
        dashboard_repaint_dynamic(ui, c, g, s);
        return;
    }
    pd_fill(c, 0, 0, c->w, c->h, BACKGROUND);
    header(ui,c);
    map_preview(ui,c,g,s);
    party_preview(ui,c,g,s);
    button(ui,c,5,163,101,31,"POKéDEX",&PD_TAB_ART[1],NULL,CP_HIT_DEX);
    button(ui,c,112,163,103,31,cp_cube_label(g),&PD_TAB_ART[3],NULL,CP_HIT_CUBE);
    dashboard_clock(ui,c);
    button(ui,c,5,201,101,32,"MAP",&PD_TAB_ART[2],NULL,CP_HIT_MAP);
    button(ui,c,112,201,115,32,"SETTINGS",NULL,&PD_ICON_GEAR,CP_HIT_MENU);
    button(ui,c,233,201,82,32,"INFO",NULL,&PD_ICON_INFO,CP_HIT_INFO);
    if (cacheable) {
        memcpy(dash_kept, c->px, (size_t) c->w * c->h * sizeof(uint32_t));
        dash_hit_count = ui->hitCount < PD_UI_MAX_HITS ? ui->hitCount : PD_UI_MAX_HITS;
        if (dash_hit_count < 0) dash_hit_count = 0;
        memcpy(dash_hits, ui->hits, sizeof(dash_hits[0]) * (size_t) dash_hit_count);
        dash_key = key;
        dash_pressed = ui->pressedId;
        dash_ok = true;
    }
}

void cp_cube_draw(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g,
                  const struct pd_snapshot *s, const struct pd_host_info *host)
{
    static const struct pd_bag_palette dark = {
        .panel={{0x556888,1},{0x293955,1},{0x304563,0}}, .desc={{0x657897,1},{0x324563,1}},
        .panelLayers=2, .tabLayers=2, .descLayers=2,
        .fill=0x1b273e, .divider=0x334461, .text=0xe8f0ff, .textShadow=PD_NO_SHADOW,
        .tabText=0xe7edf9, .tabTextShadow=PD_NO_SHADOW, .cursor=0x9bcdf5,
        .descFill=0x273a58, .descText=0xf1f5ff, .descTextShadow=PD_NO_SHADOW, .hasDivider=true
    };
    static const struct pd_bag_palette light = {
        .panel={{0x7085a4,1},{0xb6c8de,1},{0xdbe6f5,0}}, .desc={{0x647c9e,1},{0xc2d5ed,1}},
        .panelLayers=2, .tabLayers=2, .descLayers=2,
        .fill=0xecf3fb, .divider=0xcad9ec, .text=0x182944, .textShadow=PD_NO_SHADOW,
        .tabText=0x1d304c, .tabTextShadow=PD_NO_SHADOW, .cursor=0x2b5f98,
        .descFill=0xd7e6f8, .descText=0x182944, .descTextShadow=PD_NO_SHADOW, .hasDivider=true
    };
    ui->bagPalette = pd_dark ? &dark : &light;
    pd_fill(c,0,0,c->w,c->h,BACKGROUND);
    if (!ui->itemPicking) {
        panel(c,4,4,312,25,CUBEHEAD);
        button(ui,c,6,5,88,23,"BACK",NULL,&PD_ICON_ARROW_BACK,CP_HIT_HOME);
        ui_art(c,&PD_TAB_ART[3],291,8,1);
        pd_text_fit_center(c,99,pd_text_ink_y(4,25,cp_cube_label(g)),122,cp_cube_label(g),INK,PD_NO_SHADOW);
    }
    ui_bag_tab(ui,c,g,s,host,34);
}

void cp_dashboard_nav(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g)
{
    const char *labels[] = {"HOME","PARTY",cp_cube_label(g),"MAP","CARD","MENU"};
    static const int ids[] = {CP_HIT_HOME, CP_HIT_PARTY, CP_HIT_CUBE, CP_HIT_MAP, CP_HIT_INFO, CP_HIT_MENU};
    pd_fill(c,0,208,c->w,32,BACKGROUND);
    for (int i = 0; i < 6; ++i)
        button(ui,c,2+i*53,211,51,26,labels[i],NULL,NULL,ids[i]);
}

// One matchup column of a dex entry: type badges with their multiplier,
// wrapped inside the column width, most severe first (as sorted by the
// caller), stopping at the panel bottom. Returns the last row's y.
static int dex_matchups(struct pd_canvas *c, int x, int y, int w, int bottom,
                        const int *types, const int *pcts, int n)
{
    int cx = x, cy = y;
    for (int i = 0; i < n; i++) {
        char label[10];
        int pct = pcts[i];
        if (pct == 0) snprintf(label,sizeof(label),"x0");
        else if (pct == 25) snprintf(label,sizeof(label),"x0.25");
        else if (pct == 50) snprintf(label,sizeof(label),"x0.5");
        else if (pct % 100 == 0) snprintf(label,sizeof(label),"x%d",pct/100);
        else snprintf(label,sizeof(label),"%d%%",pct);
        int bw = ui_type_badge(NULL, 0, 0, types[i]);
        int lw = pd_text_width(label);
        if (cx > x && cx + bw + 2 + lw > x + w) { cx = x; cy += 13; }
        if (cy + 12 > bottom) return cy;
        ui_type_badge(c, cx, cy, types[i]);
        pd_text(c, cx + bw + 2, cy - 1, label, INK, PD_NO_SHADOW);
        cx += bw + 2 + lw + 4;
    }
    return cy;
}

void cp_dex_draw(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g,
                 const struct pd_snapshot *s)
{
    pd_fill(c,0,0,c->w,c->h,BACKGROUND);
    panel(c,5,4,310,27,HEADPANEL);
    pd_text(c,13,10,"POKéDEX",INK,PD_NO_SHADOW);
    if (!s->dexOk || !pd_dex_available(g)) {
        const char *message="Pokédex unavailable";
        panel(c,18,62,284,62,PANEL);
        pd_text_fit_center(c,27,pd_text_ink_y(62,62,message),266,message,MUTED,PD_NO_SHADOW);
        return;
    }
    struct pd_dex_entry entry;
    if (ui->dexOpen > 0 && !pd_dex_entry(g, ui->dexOpen, &entry)) ui->dexOpen=0;
    if (ui->dexOpen > 0) {
        char name[55], title[78];
        snprintf(title,sizeof(title),"#%03d  %s",entry.national,
                 pd_species_name(g,entry.species,name,sizeof(name)));
        panel(c,5,36,310,170,PANEL);
        pd_text_fit_raw(c,15,43,195,title,INK,PD_NO_SHADOW);
        button(ui,c,217,40,88,26,"BACK",NULL,&PD_ICON_ARROW_BACK,HIT_BACK);
        pd_draw_mon_icon(c,g,entry.species,14,73,false);
        pd_text_fit_raw(c,53,68,248,entry.category,MUTED,PD_NO_SHADOW);
        if (entry.type1 != PD_TYPE_NONE) {
            int tx = 53 + ui_type_badge(c, 53, 86, entry.type1) + 4;
            if (entry.type2 != entry.type1 && entry.type2 != PD_TYPE_NONE)
                ui_type_badge(c, tx, 86, entry.type2);
        }
        {   // height · weight · ability, one muted line
            char hm[32], wm[32], line[96];
            pd_dex_measures(g,&entry,hm,sizeof(hm),wm,sizeof(wm));
            snprintf(line,sizeof(line),"%s · %s%s%s",hm,wm,entry.ability1[0]?" · ":"",entry.ability1);
            pd_text_fit_raw(c,53,103,248,line,MUTED,PD_NO_SHADOW);
        }
        bool caught = pd_dex_caught(s,entry.national);
        int match_y = caught ? 150 : 122;
        if (caught && entry.description[0])
            pd_text_wrap(c,53,120,248,14,2,entry.description,INK,PD_NO_SHADOW);
        // Defensive matchups from the same chart the battle hints use,
        // most severe first so a truncated column keeps what matters.
        int weak_t[32], weak_p[32], res_t[32], res_p[32], nw = 0, nr = 0;
        for (int t = 0; t < 32; t++) {
            const char *tn = pd_type_name(g,t);
            if (!tn[0] || !strcmp(tn,"???")) continue;
            bool dup = false;   // some charts name two indices alike (ES Lucha)
            for (int k = 0; k < nw && !dup; k++) dup = !strcmp(pd_type_name(g,weak_t[k]),tn);
            for (int k = 0; k < nr && !dup; k++) dup = !strcmp(pd_type_name(g,res_t[k]),tn);
            if (dup) continue;
            int pct = pd_type_multiplier_pct(g,t,entry.type1,entry.type2);
            if (pct > 100) { weak_t[nw] = t; weak_p[nw++] = pct; }
            else if (pct < 100) { res_t[nr] = t; res_p[nr++] = pct; }
        }
        for (int i = 1; i < nw; i++) for (int j = i; j > 0 && weak_p[j] > weak_p[j-1]; j--) {
            int tt = weak_t[j], tp = weak_p[j]; weak_t[j] = weak_t[j-1]; weak_p[j] = weak_p[j-1]; weak_t[j-1] = tt; weak_p[j-1] = tp;
        }
        for (int i = 1; i < nr; i++) for (int j = i; j > 0 && res_p[j] < res_p[j-1]; j--) {
            int tt = res_t[j], tp = res_p[j]; res_t[j] = res_t[j-1]; res_p[j] = res_p[j-1]; res_t[j-1] = tt; res_p[j-1] = tp;
        }
        int used_bottom = match_y;
        if (nw) {
            pd_text(c,15,match_y,"WEAK TO",MUTED,PD_NO_SHADOW);
            used_bottom = dex_matchups(c,15,match_y+13,142,202,weak_t,weak_p,nw) + 12;
        }
        if (nr) {
            pd_text(c,163,match_y,"RESISTS",MUTED,PD_NO_SHADOW);
            int b = dex_matchups(c,163,match_y+13,142,202,res_t,res_p,nr) + 12;
            if (b > used_bottom) used_bottom = b;
        }
        if (entry.statCount == 6 && used_bottom + 18 <= 204) {
            char stats[96];
            snprintf(stats,sizeof(stats),"HP%d ATK%d DEF%d SPA%d SPD%d SPE%d",
                     entry.stats[0],entry.stats[1],entry.stats[2],entry.stats[3],entry.stats[4],entry.stats[5]);
            pd_text_fit_raw(c,15,used_bottom+6,290,stats,MUTED,PD_NO_SHADOW);
        }
        return;
    }
    // The save and the ROM jointly bound the list on each supported build.
    int count = s->dexCount < g->cfg->nationalCount ? s->dexCount : g->cfg->nationalCount;
    ui_add_scroll_hit(ui,5,35,310,DEX_ROWS*23,HIT_DEX_LIST);
    for (int i = 0; i < DEX_ROWS && i+ui->dexScroll < count; ++i) {
        int national = 1+i+ui->dexScroll, y = 35+23*i;
        int species = pd_dex_species(g,national);
        bool seen = species > 0 && pd_dex_seen(s,national);
        char name[55], label[78];
        snprintf(label,sizeof(label),"#%03d  %s",national,
                 seen ? pd_species_name(g,species,name,sizeof(name)) : "???");
        panel(c,5,y,310,22,PANEL);
        pd_text_fit_raw(c,13,y+3,seen ? 185 : 273,label,seen ? INK : MUTED,PD_NO_SHADOW);
        if (seen) {
            int t1, t2;
            pd_species_type_pair(g,species,&t1,&t2);
            if (t1 != PD_TYPE_NONE) {
                int w2 = (t2 != t1 && t2 != PD_TYPE_NONE) ? ui_type_badge(NULL,0,0,t2) + 3 : 0;
                int w1 = ui_type_badge(NULL,0,0,t1);
                int bx = 288 - w1 - w2;
                int bw = ui_type_badge(c,bx,y+5,t1);
                if (w2) ui_type_badge(c,bx+bw+3,y+5,t2);
            }
        }
        if (seen) ui_add_scroll_hit(ui,5,y,310,22,HIT_DEX_ROW+national);
        if (pd_dex_caught(s,national)) ui_mono(c,&PD_ICON_CHECK,292,y+6,1,0x72da71);
    }
    if (ui->dexScroll > 0) button(ui,c,5,175,88,27,"PREV",NULL,&PD_ICON_ARROW_BACK,HIT_DEX_PREV);
    if (ui->dexScroll+DEX_ROWS < count) button(ui,c,227,175,88,27,"NEXT",NULL,&PD_ICON_CHEVRON_RIGHT,HIT_DEX_NEXT);
}

bool cp_dex_touch(struct pd_ui *ui, int id)
{
    if (id == HIT_BACK && ui->dexOpen > 0) ui->dexOpen = 0;
    else if (id == HIT_DEX_PREV && ui->dexScroll >= DEX_ROWS) ui->dexScroll -= DEX_ROWS;
    else if (id == HIT_DEX_NEXT) {
        int count = ui->drawn->dexCount < ui->drawnGame->cfg->nationalCount ?
                    ui->drawn->dexCount : ui->drawnGame->cfg->nationalCount;
        if (ui->dexScroll+DEX_ROWS < count) ui->dexScroll += DEX_ROWS;
    }
    else if (id > HIT_DEX_ROW && id < HIT_DEX_READ_ONLY) {
        int national = id-HIT_DEX_ROW;
        struct pd_dex_entry entry;
        if (pd_dex_seen(ui->drawn,national) && pd_dex_entry(ui->drawnGame,national,&entry))
            ui->dexOpen = national;
    } else return false;
    return true;
}
