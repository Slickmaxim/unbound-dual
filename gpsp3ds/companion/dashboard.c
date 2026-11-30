#include "dashboard.h"
#include "companion.h"
#include "vendor/pd_dex.h"
#include "vendor/pd_icon.h"
#include "vendor/pd_map.h"
#include "vendor/pd_tables.h"

#include <stdio.h>

enum {
    BACKGROUND = 0x10192e, INK = 0xe7edf9, MUTED = 0xb0bdd5,
    PANEL = 0x28354e, RIM = 0x596988, EDGE = 0x8b99b4,
    BUTTON = 0x334766, BUTTON_LOW = 0x27364f,
    DEX_ROWS = 6
};

static void panel(struct pd_canvas *c, int x, int y, int w, int h, uint32_t fill)
{
    pd_round_rect(c, x, y, w, h, 6, RIM);
    pd_round_rect(c, x+1, y+1, w-2, h-2, 5, fill);
}

static void tile_face(struct pd_canvas *c, int x, int y, int w, int h, bool down)
{
    pd_round_rect(c, x, y, w, h, 6, down ? INK : EDGE);
    pd_two_tone(c, x+1, y+1, w-2, h-2, 5, down ? 0x495f86 : BUTTON, BUTTON_LOW, 1);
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

static void header(struct pd_ui *ui, struct pd_canvas *c)
{
    panel(c, 4, 4, 312, 27, 0x1b2740);
    // Pixel version of the concept's red-and-white ball mark.
    pd_round_rect(c, 10, 9, 18, 17, 7, 0x090f1f);
    pd_round_rect(c, 11, 10, 16, 15, 6, 0xf3f5ff);
    pd_clip(c, 11, 10, 16, 7);
    pd_round_rect(c, 11, 10, 16, 15, 6, 0xe65662);
    pd_unclip(c);
    pd_fill(c, 11, 17, 16, 2, 0x172238);
    pd_round_rect(c, 16, 15, 6, 6, 2, 0x172238);
    pd_round_rect(c, 17, 16, 4, 4, 1, INK);
    pd_fill(c,32,26,271,1,0x334766);
    pd_text(c, 33, 9, "Unbound Dual", INK, BACKGROUND);
    pd_text_right(c, 284, 10, "Unbound (GBA)", MUTED, PD_NO_SHADOW);

    if (ui->dashboardBattery >= 0) {
        int level = ui->dashboardBattery;
        uint32_t charge = level < 2 ? 0xef7176 : 0x80e879;
        pd_round_rect(c, 289, 11, 20, 12, 3, level < 2 ? 0xd9989d : 0xb2e7bd);
        pd_round_rect(c, 290, 12, 18, 10, 2, 0x213c34);
        pd_fill(c, 309, 14, 2, 6, MUTED);
        pd_fill(c, 291, 13, level * 3, 8, charge);
    }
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

static void party_preview(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g,
                          const struct pd_snapshot *s)
{
    panel(c, 169, 37, 146, 117, PANEL);
    ui_add_hit(ui, 169, 37, 146, 117, CP_HIT_PARTY);
    pd_round_rect(c, 175, 42, 10, 11, 2, INK);
    pd_fill(c, 176, 44, 8, 7, PANEL);
    pd_text(c, 189, 39, "PARTY", INK, PD_NO_SHADOW);
    pd_fill(c,175,54,134,1,0x455571);
    for (int i = 0; i < PD_PARTY_SIZE; ++i) {
        int x = 174+i%3*46, y = 57+i/3*46;
        panel(c, x, y, 43, 43, 0x303c56);
        if (i >= s->partyCount) continue;
        const struct pd_mon *m = &s->party[i];
        bool fainted = !m->egg && m->hp <= 0;
        pd_clip(c,x+1,y+1,41,31);
        pd_draw_mon_icon_shiny(c, g, m->egg && g->cfg->eggSpecies ? g->cfg->eggSpecies : m->species,
                              m->shiny, x+5, y-1, 1, fainted);
        pd_unclip(c);
        if (!m->egg && m->maxHp > 0) {
            int hp = m->hp > m->maxHp ? m->maxHp : m->hp;
            int fill = hp > 0 ? (hp*33 + m->maxHp-1)/m->maxHp : 0;
            uint32_t bar = hp*5 <= m->maxHp ? 0xea686c : hp*2 <= m->maxHp ? 0xf2c563 : 0x72da71;
            pd_round_rect(c, x+4, y+33, 35, 7, 2, 0x142132);
            if (fill) pd_round_rect(c, x+5, y+34, fill, 5, 1, bar);
        }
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

void cp_dashboard_draw(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g,
                       const struct pd_snapshot *s)
{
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
        panel(c,4,4,312,25,0x233450);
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

void cp_dex_draw(struct pd_ui *ui, struct pd_canvas *c, const struct pd_game *g,
                 const struct pd_snapshot *s)
{
    pd_fill(c,0,0,c->w,c->h,BACKGROUND);
    panel(c,5,4,310,27,0x1b2740);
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
        panel(c,5,38,310,129,PANEL);
        pd_text_fit_raw(c,15,45,288,title,INK,PD_NO_SHADOW);
        pd_draw_mon_icon(c,g,entry.species,14,73,false);
        pd_text_fit_raw(c,53,68,248,entry.category,MUTED,PD_NO_SHADOW);
        if (pd_dex_caught(s,entry.national))
            pd_text_wrap(c,53,89,248,16,4,entry.description,INK,PD_NO_SHADOW);
        button(ui,c,5,174,88,28,"BACK",NULL,&PD_ICON_ARROW_BACK,HIT_BACK);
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
        pd_text_fit_raw(c,13,y+3,273,label,seen ? INK : MUTED,PD_NO_SHADOW);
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
