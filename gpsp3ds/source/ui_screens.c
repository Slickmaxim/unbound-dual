#ifdef CP_ENABLED
#include "../companion/localization.h"
#else
#define ud_tr(s) (s)
#endif
#include "ui_screens.h"
#include <stdio.h>
#include <string.h>

/* Dark slate frames shared by the companion dashboard and emulator menus. */
#ifdef CP_ENABLED
#define C_BG      UI_RGB(0x10, 0x19, 0x2E)
#define C_BG2     UI_RGB(0x1B, 0x27, 0x40)
#define C_PANEL   UI_RGB(0x24, 0x31, 0x49)
#define C_ROW     UI_RGB(0x33, 0x47, 0x66)
#define C_ROW_SEL UI_RGB(0x45, 0x60, 0x82)
#define C_ACCENT  UI_RGB(0x9C, 0xBD, 0xF2)
#else
/* theme */
#define C_BG      UI_RGB(0x0E, 0x11, 0x17)
#define C_BG2     UI_RGB(0x16, 0x1A, 0x23)
#define C_PANEL   UI_RGB(0x1B, 0x20, 0x2A)
#define C_ROW     UI_RGB(0x20, 0x26, 0x31)
#define C_ROW_SEL UI_RGB(0x2A, 0x33, 0x45)
#define C_ACCENT  UI_RGB(0x4E, 0x8D, 0xFF)
#endif
#define C_ACCENT2 UI_RGB(0x8F, 0x6B, 0xFF)
#define C_TEXT    UI_RGB(0xEC, 0xEF, 0xF4)
#define C_DIM     UI_RGB(0x8B, 0x94, 0xA7)
#define C_FAINT   UI_RGB(0x4A, 0x52, 0x63)
#define C_TRACK   UI_RGB(0x37, 0x3F, 0x50)
#define C_GOOD    UI_RGB(0x5F, 0xD3, 0x93)
#define C_BAD     UI_RGB(0xFF, 0x6E, 0x6E)
#define C_WARN    UI_RGB(0xFF, 0xC1, 0x5C)

#define ROW_X 6
#define ROW_W (UI_W - 12)
#define ROW_H (MENU_ROW_H - 3)
#define VAL_R (ROW_X + ROW_W - 10)
#define CHOICE_W 120
#define SLIDER_X0 150
#define SLIDER_X1 (UI_W - 64)
#define TAB_Y 3
#define TAB_H 24
#define BACK_X 4
#define BACK_W 25
#define TAB_X 33
#define TAB_GAP 3
#define MAX_TABS 8

#define C_EDGE UI_RGB(0x8B, 0x99, 0xB4)
#define C_RIM UI_RGB(0x59, 0x69, 0x88)
#define C_LOW UI_RGB(0x27, 0x36, 0x4F)
#define C_INK UI_RGB(0xE7, 0xED, 0xF9)
#define C_NOTE UI_RGB(0xB0, 0xBD, 0xD5)

static void menu_frame(int x, int y, int w, int h, int radius, uint16_t edge, uint16_t fill)
{
   ui_rrect(x,y,w,h,radius,edge);
   ui_rrect(x+1,y+1,w-2,h-2,radius-1,fill);
}

static void menu_tile(int x, int y, int w, int h, int selected)
{
   menu_frame(x,y,w,h,5,selected ? C_EDGE : C_RIM,selected ? C_ROW_SEL : C_ROW);
   ui_fill(x+2,y+h/2,w-4,h/2-2,selected ? C_ROW : C_LOW);
}

static void menu_text(const ui_font *font, int x, int y, int h, const char *label,
                      uint16_t color, int width, bool centered)
{
   const char *s=ud_tr(label);
   int first=font->height, last=-1, advance=0;
   while (*s) {
      const ui_glyph *glyph=ui_glyph_of(font,ui_utf8_next(&s));
      advance+=glyph->adv;
      if (!glyph->h) continue;
      if (glyph->y<first) first=glyph->y;
      if (glyph->y+glyph->h-1>last) last=glyph->y+glyph->h-1;
   }
   if (last<first) return;
   if (centered && advance<width) x+=(width-advance)/2;
   ui_text(font,x,y+(h-(last-first+1)+1)/2-first,label,color,width);
}

static const ui_font *fit_font(const ui_font *preferred, const char *value, int width)
{
   return ui_text_w(preferred,value)>width ? &ui_font_small : preferred;
}

static void draw_help(const char *help, const char *note, int note_ok)
{
   const int top=MENU_FOOT_Y, height=UI_H-top-3;
   menu_frame(4,top,312,height,5,C_RIM,C_BG2);
   if (note && *note) {
      ui_circle(13,top+height/2,3,note_ok ? C_GOOD : C_BAD);
      menu_text(&ui_font_small,22,top,height,note,note_ok ? C_GOOD : C_BAD,286,false);
      return;
   }
   if (!help || !*help) return;
   const char *nl=strchr(help,'\n');
   if (nl) {
      char line[224];
      size_t n=(size_t)(nl-help);
      if (n>=sizeof(line)) n=sizeof(line)-1;
      // The cut must end between characters for localized help.
      while (n && ((unsigned char)help[n]&0xc0)==0x80) --n;
      memcpy(line,help,n);
      line[n]=0;
      menu_text(&ui_font_small,11,top+1,12,line,C_NOTE,298,false);
      menu_text(&ui_font_small,11,top+14,12,nl+1,C_NOTE,298,false);
   } else {
      menu_text(&ui_font_small,11,top,height,help,C_NOTE,298,false);
   }
}

static void draw_toggle(int rx, int cy, int on, int disabled)
{
   int x=rx-38, y=cy-9;
   uint16_t border=disabled ? C_FAINT : C_RIM;
   uint16_t fill=on && !disabled ? UI_RGB(0x2E,0x68,0x54) : C_BG2;
   menu_frame(x,y,38,18,7,border,fill);
   ui_rrect(on ? rx-15 : x+4,y+4,11,10,3,
            disabled ? C_DIM : on ? C_GOOD : C_NOTE);
}

static void draw_choice(int rx, int y, int h, const char *value, int sel, int disabled)
{
   int x=rx-CHOICE_W, cy=y+h/2, label_width=CHOICE_W-38;
   uint16_t arrow=disabled ? C_FAINT : sel ? C_ACCENT : C_NOTE;
   menu_frame(x,y+3,CHOICE_W,h-6,5,C_RIM,C_BG2);
   ui_arrow(x+11,cy,4,-1,arrow);
   ui_arrow(rx-11,cy,4,1,arrow);
   menu_text(fit_font(&ui_font_bold,value,label_width),x+19,y,h,value,
             disabled ? C_DIM : C_INK,label_width,true);
}

int scr_menu_slider_value(const ui_row *row, int x)
{
   int clamped=x<SLIDER_X0 ? SLIDER_X0 : x>SLIDER_X1 ? SLIDER_X1 : x;
   int track=SLIDER_X1-SLIDER_X0;
   return row->vmin + ((clamped-SLIDER_X0)*(row->vmax-row->vmin)+track/2)/track;
}

static void draw_slider(int y, int h, const ui_row *r, int sel)
{
   int cy=y+h/2, x0=SLIDER_X0, x1=SLIDER_X1;
   int span=r->vmax-r->vmin;
   if (span<=0) span=1;
   int kx=x0+(r->v-r->vmin)*(x1-x0)/span;
   int zero=(r->vmin<0&&r->vmax>0) ? x0-r->vmin*(x1-x0)/span : x0;
   int a=zero<kx ? zero : kx, b=zero<kx ? kx : zero;
   menu_frame(x0,cy-3,x1-x0,6,2,C_RIM,C_BG2);
   if (b>a) ui_fill(a,cy-1,b-a,3,r->disabled ? C_FAINT : C_ACCENT);
   menu_frame(kx-5,cy-6,11,12,3,sel ? C_ACCENT : C_RIM,r->disabled ? C_DIM : C_INK);
   menu_text(&ui_font_small,SLIDER_X1+8,y,h,r->value ? r->value : "",r->disabled ? C_DIM : C_INK,
             VAL_R-SLIDER_X1-8,true);
}

// Drawing and touch share the same rectangles. Localized labels get a wider
// tile whenever space permits.
static void tab_layout(const ui_menu *m, int *xs, int *ws)
{
   int n=m->ntabs<MAX_TABS ? m->ntabs : MAX_TABS, total=0, x=TAB_X;
   for (int i=0;i<n;++i) {
      ws[i]=ui_text_w(&ui_font_bold,m->tabs[i])+10;
      total+=ws[i];
   }
   int available=UI_W-4-TAB_X-(n-1)*TAB_GAP;
   for (int i=0;i<n;++i) {
      int wanted=ws[i];
      int width=total>available ? wanted*available/total : wanted+(available-total)/(n-i);
      xs[i]=x;
      ws[i]=width;
      x+=width+TAB_GAP;
      available-=width;
      total-=wanted;
   }
}

void scr_menu(const ui_menu *m)
{
   int xs[MAX_TABS],ws[MAX_TABS];
   tab_layout(m,xs,ws);
   ui_clear(C_BG);

   menu_tile(BACK_X,TAB_Y,BACK_W,TAB_H,0);
   ui_arrow(BACK_X+BACK_W/2,TAB_Y+TAB_H/2,5,-1,C_INK);
   for (int i=0;i<m->ntabs && i<MAX_TABS;++i) {
      int on=i==m->tab, width=ws[i]-6;
      const ui_font *font=fit_font(on ? &ui_font_bold : &ui_font_body,m->tabs[i],width);
      menu_tile(xs[i],TAB_Y,ws[i],TAB_H,on);
      menu_text(font,xs[i]+3,TAB_Y,TAB_H,m->tabs[i],on ? C_INK : C_NOTE,width,true);
      if (on) ui_fill(xs[i]+ws[i]/2-5,TAB_Y+TAB_H-3,10,1,C_ACCENT);
   }

   for (int i=0;i<MENU_ROWS_VIS && m->scroll+i<m->nrows;++i) {
      const ui_row *r=&m->rows[m->scroll+i];
      int y=MENU_LIST_Y+i*MENU_ROW_H, h=ROW_H;
      int selected=m->scroll+i==m->sel;
      if (r->kind==ROW_HEADER) {
         menu_text(&ui_font_bold,ROW_X+6,y,h,r->label,C_ACCENT,ROW_W-12,false);
         continue;
      }
      menu_frame(ROW_X,y,ROW_W,h,5,selected ? C_EDGE : C_RIM,selected ? C_ROW : C_PANEL);
      if (selected) ui_rrect(ROW_X+3,y+5,2,h-10,1,C_ACCENT);

      uint16_t label_color=r->disabled ? C_DIM : r->danger ? C_BAD : C_INK;
      int label_width=ROW_W-36;
      if (r->kind==ROW_SLIDER) label_width=SLIDER_X0-ROW_X-24;
      if (r->kind==ROW_CHOICE) label_width=ROW_W-CHOICE_W-26;
      if (r->kind==ROW_TOGGLE) label_width=ROW_W-67;
      if ((r->kind==ROW_ACTION || r->kind==ROW_INFO) && r->value) {
         int value_right=r->kind==ROW_ACTION ? VAL_R-14 : VAL_R;
         int value_width=ui_text_w(&ui_font_small,r->value), max_value=ROW_W-98;
         if (value_width>max_value) value_width=max_value;
         label_width=value_right-value_width-(ROW_X+12)-9;
         if (value_width>0)
            menu_text(&ui_font_small,value_right-value_width,y,h,r->value,C_NOTE,value_width,false);
      }
      menu_text(fit_font(&ui_font_body,r->label,label_width),ROW_X+12,y,h,
                r->label,label_color,label_width,false);
      switch (r->kind) {
         case ROW_ACTION: ui_arrow(VAL_R-4,y+h/2,4,1,selected ? C_ACCENT : C_NOTE); break;
         case ROW_CHOICE: draw_choice(VAL_R+4,y,h,r->value ? r->value : "",selected,r->disabled); break;
         case ROW_TOGGLE: draw_toggle(VAL_R,y+h/2,r->on,r->disabled); break;
         case ROW_SLIDER: draw_slider(y,h,r,selected); break;
      }
   }

   if (m->nrows>MENU_ROWS_VIS) {
      int track=MENU_ROWS_VIS*MENU_ROW_H-4, bar=track*MENU_ROWS_VIS/m->nrows;
      if (bar<6) bar=6;
      int pos=(track-bar)*m->scroll/(m->nrows-MENU_ROWS_VIS);
      ui_rrect(UI_W-4,MENU_LIST_Y,2,track,1,C_BG2);
      ui_rrect(UI_W-4,MENU_LIST_Y+pos,2,bar,1,C_RIM);
   }
   draw_help(m->help,m->note,m->note_ok);
}

ui_hit scr_menu_hit(const ui_menu *m, int x, int y)
{
   ui_hit h={HIT_NONE,0,0,ZONE_LABEL,0};
   if (y>=TAB_Y && y<TAB_Y+TAB_H) {
      if (x>=BACK_X && x<BACK_X+BACK_W) {
         h.what=HIT_MENU_BACK;
         return h;
      }
      int xs[MAX_TABS],ws[MAX_TABS];
      tab_layout(m,xs,ws);
      for (int i=0;i<m->ntabs && i<MAX_TABS;++i)
         if (x>=xs[i] && x<xs[i]+ws[i]) {
            h.what=HIT_TAB;
            h.tab=i;
            return h;
         }
   }
   if (x>=ROW_X && x<ROW_X+ROW_W && y>=MENU_LIST_Y && y<MENU_LIST_Y+MENU_ROWS_VIS*MENU_ROW_H) {
      int offset=y-MENU_LIST_Y;
      int idx=m->scroll+offset/MENU_ROW_H;
      if (idx>=m->nrows || offset%MENU_ROW_H>=ROW_H || m->rows[idx].kind==ROW_HEADER)
         return h;
      const ui_row *r=&m->rows[idx];
      h.what=HIT_ROW;
      h.row=idx;
      if (r->kind==ROW_CHOICE && x>=VAL_R+4-CHOICE_W)
         h.zone=x<VAL_R+4-CHOICE_W/2 ? ZONE_DEC : ZONE_INC;
      else if (r->kind==ROW_TOGGLE)
         h.zone=ZONE_TOGGLE;
      else if (r->kind==ROW_SLIDER && x>=SLIDER_X0-12 && x<=SLIDER_X1+12) {
         h.zone=ZONE_SLIDER;
         h.slider_v=scr_menu_slider_value(r,x);
      }
   }
   return h;
}

/* ---- game list ---- */

static void icon_folder(int x, int y, uint16_t c)
{
   ui_rrect(x, y + 2, 7, 4, 1, c);
   ui_rrect(x, y + 4, 16, 11, 2, c);
}

static void icon_cart(int x, int y, uint16_t c)
{
#ifdef CP_ENABLED
   (void)c;
   ui_circle(x+8,y+7,7,C_BG);
   ui_circle(x+8,y+7,6,C_TEXT);
   ui_circle(x+8,y+5,4,UI_RGB(0xDE,0x59,0x64));
   ui_fill(x+2,y+6,13,2,C_BG);
   ui_circle(x+8,y+7,3,C_BG);
   ui_circle(x+8,y+7,2,C_TEXT);
#else
   ui_rrect(x + 1, y, 14, 15, 2, c);
   ui_fill(x + 4, y + 3, 8, 5, C_BG);
   ui_fill(x + 3, y + 11, 10, 1, C_BG);
#endif
}

const char *scr_browser_notice;

void scr_browser(const char *path, const char *const *names, const unsigned char *isdir,
                 int n, int sel, int top)
{
   int i;
   ui_clear(C_BG);
   ui_vgradient(0, 0, UI_W, 36, C_BG2, C_BG);
#ifdef CP_ENABLED
   ui_rrect(5,3,310,32,5,C_ROW);
   ui_text(&ui_font_title, 11, 3, ud_tr("Select ROM"), C_TEXT, UI_W - 22);
   ui_text(&ui_font_small, 11, 23, path, C_TEXT, UI_W - 22);
#else
   ui_text(&ui_font_title, 10, 3, "gpSP 3D", C_TEXT, 0);
   ui_rrect(92, 8, 30, 15, 7, C_ACCENT2);
   ui_text_center(&ui_font_small, 107, 9, "3D", C_TEXT);
   ui_text_right(&ui_font_small, UI_W - 10, 10, "v" GPSP3D_VERSION "  by bheppe", C_DIM);
   ui_text(&ui_font_small, 10, 24, path, C_FAINT, UI_W - 20);
#endif

   if (!n)
      ui_text_center(&ui_font_body, UI_W / 2, 110, "No GBA games in this folder", C_DIM);
   for (i = 0; i < LIST_ROWS && top + i < n; i++)
   {
      int y = LIST_Y + i * LIST_ROW_H, idx = top + i, h = LIST_ROW_H - 2;
      int s = idx == sel;
      if (s)
      {
         ui_rrect(ROW_X, y, ROW_W, h, 7, C_ROW_SEL);
         ui_fill(ROW_X, y + 5, 3, h - 10, C_ACCENT);
      }
      if (isdir[idx])
         icon_folder(ROW_X + 10, y + 3, s ? C_WARN : UI_RGB(0xB0, 0x8A, 0x45));
      else
         icon_cart(ROW_X + 10, y + 3, s ? C_ACCENT : C_FAINT);
      ui_text_vc(&ui_font_body, ROW_X + 34, y, h, names[idx], s ? C_TEXT : UI_RGB(0xC5, 0xCB, 0xD6), ROW_W - 50);
   }
   if (n > LIST_ROWS)
   {
      int track = LIST_ROWS * LIST_ROW_H - 4;
      int bar = track * LIST_ROWS / n;
      if (bar < 12) bar = 12;
      ui_rrect(UI_W - 4, LIST_Y + (track - bar) * top / (n - LIST_ROWS), 3, bar, 1, C_FAINT);
   }
   ui_fill(0, 214, UI_W, 26, C_BG2);
   if (scr_browser_notice)
   {
      ui_circle(16, 227, 4, C_ACCENT);
      ui_text_vc(&ui_font_small, 26, 214, 26, scr_browser_notice, C_TEXT, UI_W - 36);
   }
   else
      ui_text_vc(&ui_font_small, 10, 214, 26, "A or tap: open     B: back     START: quit", C_DIM, 0);
}

int scr_browser_hit(int y, int top, int n)
{
   int idx;
   if (y < LIST_Y || y >= LIST_Y + LIST_ROWS * LIST_ROW_H)
      return -1;
   idx = top + (y - LIST_Y) / LIST_ROW_H;
   return idx < n ? idx : -1;
}

/* ---- in-game panel ---- */

void scr_hud(const ui_hud *h)
{
   char buf[48];
   int i;
   ui_clear(C_BG);
   ui_vgradient(0, 0, UI_W, 34, C_BG2, C_BG);
   ui_text(&ui_font_bold, 10, 8, h->title, C_TEXT, UI_W - 110);
   ui_text_right(&ui_font_small, UI_W - 10, 11, "gpSP 3D v" GPSP3D_VERSION, C_FAINT);

   /* speed card */
   ui_rrect(8, 40, 148, 70, 12, C_PANEL);
   snprintf(buf, sizeof(buf), "%.0f", h->fps);
   {
      int x = ui_text(&ui_font_big, 20, 48, buf, h->fps >= 58.5f ? C_GOOD : (h->fps >= 50 ? C_WARN : C_BAD), 0);
      ui_text(&ui_font_body, x + 4, 63, "fps", C_DIM, 0);
   }
   if (h->skipped >= 0.5f)
   {
      snprintf(buf, sizeof(buf), ud_tr("skipped %.0f/s (%.0f%%)"), h->skipped,
               h->fps > 0 ? h->skipped * 100.0f / h->fps : 0.0f);
      ui_text(&ui_font_small, 20, 88, buf, C_WARN, 130);
   }
   else
      ui_text(&ui_font_small, 20, 88, "no frames skipped", C_DIM, 130);

   /* 3D card */
   ui_rrect(164, 40, 148, 70, 12, C_PANEL);
   if (h->stereo)
   {
      ui_rrect(176, 52, 34, 18, 9, C_ACCENT2);
      ui_text_center(&ui_font_bold, 193, 52, "3D", C_TEXT);
      snprintf(buf, sizeof(buf), ud_tr("depth %d%%"), h->depth_pct);
      ui_text(&ui_font_body, 218, 53, buf, C_TEXT, 90);
      ui_text(&ui_font_small, 176, 84, "Use the 3D slider", C_DIM, 130);
   }
   else
   {
      ui_rrect(176, 52, 34, 18, 9, C_TRACK);
      ui_text_center(&ui_font_bold, 193, 52, "2D", C_DIM);
      ui_text(&ui_font_small, 176, 84, "Raise the 3D slider", C_DIM, 130);
   }

   if (h->show_stats)
   {
      ui_rrect(8, 118, UI_W - 16, 18 + h->nstats * 15, 10, C_PANEL);
      for (i = 0; i < h->nstats; i++)
      {
         int y = 126 + i * 15;
         ui_text(&ui_font_small, 20, y, h->stat_label[i], C_DIM, 0);
         ui_text(&ui_font_small, 96, y, h->stat_value[i], C_TEXT, UI_W - 112);
      }
   }
   if (h->warning)
      ui_text_center(&ui_font_small, UI_W / 2, 200, h->warning, C_WARN);

   ui_fill(0, 216, UI_W, 24, C_BG2);
   {
      const char *t = "Tap the screen for the menu";
      int w = ui_text_w(&ui_font_body, t), x = (UI_W - w) / 2 + 7;
      ui_circle(x - 12, 228, 4, C_ACCENT);
      ui_text(&ui_font_body, x, 219, t, C_DIM, 0);
   }
}

void scr_message(const char *title, const char *body, const char *hint)
{
   int y = 60, lines = 0;
   body = ud_tr(body);
   const char *p;
   ui_clear(C_BG);
   for (p = body; p && *p; p++)
      if (*p == '\n') lines++;
   ui_rrect(16, 40, UI_W - 32, 110 + lines * 16, 14, C_PANEL);
   ui_text(&ui_font_title, 32, 52, title, C_TEXT, UI_W - 64);
   y = 84;
   if (body)
   {
      char line[224];
      const char *s = body;
      while (*s)
      {
         const char *nl = strchr(s, '\n');
         int n = nl ? (int)(nl - s) : (int)strlen(s);
         if (n >= (int)sizeof(line)) n = sizeof(line) - 1;
         memcpy(line, s, n);
         line[n] = 0;
         ui_text(&ui_font_body, 32, y, line, C_DIM, UI_W - 64);
         y += 17;
         if (!nl) break;
         s = nl + 1;
      }
   }
   if (hint)
   {
      ui_fill(0, 216, UI_W, 24, C_BG2);
      ui_text_center(&ui_font_body, UI_W / 2, 219, hint, C_ACCENT);
   }
}
