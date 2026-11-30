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
   if (ui_text_w(preferred,value)<=width) return preferred;
   if (preferred==&ui_font_title && ui_text_w(&ui_font_bold,value)<=width)
      return &ui_font_bold;
   return ui_text_w(&ui_font_body,value)<=width ? &ui_font_body : &ui_font_small;
}

#define UI_LINE_BYTES 128

// Wrap a translated string on words and UTF-8 boundaries. Paths and other
// unbroken tokens can continue on the next line.
static int wrap_lines(const ui_font *font, const char *text, int width,
                      int limit, char lines[][UI_LINE_BYTES])
{
   const char *s=ud_tr(text ? text : "");
   int count=0;
   for (; *s && count<limit; ++count) {
      while (*s==' ' || *s=='\r') ++s;
      if (!*s) break;
      const char *p=s, *word_end=NULL;
      int used=0;
      while (*p && *p!='\n') {
         const char *next=p;
         int advance=ui_glyph_of(font,ui_utf8_next(&next))->adv;
         if ((next-s)>=UI_LINE_BYTES || (used+advance>width && p>s)) break;
         if (*p==' ') word_end=p;
         used+=advance;
         p=next;
      }
      const char *end=(*p && *p!='\n' && word_end && word_end>s) ? word_end : p;
      size_t len=(size_t)(end-s);
      memcpy(lines[count],s,len);
      lines[count][len]=0;
      s=end;
      while (*s==' ' || *s=='\r') ++s;
      if (*s=='\n') ++s;
   }
   if (*s && count) {
      char *last=lines[count-1];
      size_t len=strlen(last);
      int ellipsis=ui_text_w(font,"...");
      while (len && (len+4>UI_LINE_BYTES || ui_text_w(font,last)+ellipsis>width)) {
         do --len; while (len && ((unsigned char)last[len]&0xc0)==0x80);
         last[len]=0;
      }
      memcpy(last+len,"...",4);
   }
   return count;
}

static void draw_help(const char *help, const char *note, int note_ok)
{
   const int top=MENU_FOOT_Y, height=UI_H-top-3;
   bool status=note && *note;
   uint16_t color=status ? (note_ok ? C_GOOD : C_BAD) : C_NOTE;
   int x=status ? 22 : 11;
   char lines[2][UI_LINE_BYTES];
   int count=wrap_lines(&ui_font_small,status ? note : help,309-x,2,lines);
   menu_frame(4,top,312,height,5,C_RIM,C_BG2);
   if (status) ui_circle(13,top+height/2,3,color);
   for (int i=0;i<count;++i)
      menu_text(&ui_font_small,x,top+(height-count*13)/2+i*13,13,lines[i],color,309-x,false);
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
   int n=m->ntabs<MAX_TABS ? m->ntabs : MAX_TABS, x=TAB_X;
   int available=UI_W-4-TAB_X-(n-1)*TAB_GAP, minimum=0, total_extra=0;
   int extra[MAX_TABS];
   for (int i=0;i<n;++i) {
      ws[i]=ui_text_w(&ui_font_small,m->tabs[i])+6;
      extra[i]=ui_text_w(&ui_font_bold,m->tabs[i])+10-ws[i];
      minimum+=ws[i];
      total_extra+=extra[i];
   }
   int remaining=available-minimum;
   for (int i=0;i<n;++i) {
      int width;
      if (remaining<0)
         width=ws[i]*available/minimum;
      else if (total_extra>remaining)
         width=ws[i]+extra[i]*remaining/total_extra;
      else
         width=ws[i]+extra[i]+(remaining-total_extra)/(n-i);
      if (i==n-1) width=available;
      minimum-=ws[i];
      total_extra-=extra[i];
      xs[i]=x;
      ws[i]=width;
      x+=width+TAB_GAP;
      available-=width;
      remaining=available-minimum;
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

// Keep the current folder visible, even for a deep SD card path.
static void browser_path(const char *path)
{
   const ui_font *font=&ui_font_small;
   if (ui_text_w(font,path)<=296) {
      menu_text(font,12,19,14,path,C_NOTE,296,false);
      return;
   }
   int width=ui_text_w(font,path);
   int prefix=ui_text_w(font,"...");
   while (*path && width+prefix>296)
      width-=ui_glyph_of(font,ui_utf8_next(&path))->adv;
   menu_text(font,12,19,14,"...",C_NOTE,prefix,false);
   menu_text(font,12+prefix,19,14,path,C_NOTE,296-prefix,false);
}

void scr_browser(const char *path, const char *const *names, const unsigned char *isdir,
                 int n, int sel, int top)
{
   ui_clear(C_BG);
   menu_frame(4,3,312,33,5,C_RIM,C_ROW);
#ifdef CP_ENABLED
   menu_text(&ui_font_bold,12,4,17,"Select ROM",C_INK,296,false);
#else
   menu_text(&ui_font_bold,12,4,17,"gpSP 3D",C_INK,296,false);
#endif
   browser_path(path);
   if (!n) {
      menu_frame(22,91,276,46,6,C_RIM,C_PANEL);
      menu_text(&ui_font_body,30,91,46,"No GBA games in this folder",C_NOTE,260,true);
   }
   for (int i=0;i<LIST_ROWS && top+i<n;++i) {
      int y=LIST_Y+i*LIST_ROW_H, idx=top+i, h=LIST_ROW_H-2;
      bool selected=idx==sel;
      menu_frame(ROW_X,y,ROW_W,h,5,selected ? C_EDGE : C_RIM,selected ? C_ROW_SEL : C_PANEL);
      if (selected) ui_rrect(ROW_X+3,y+4,2,h-8,1,C_ACCENT);
      if (isdir[idx])
         icon_folder(ROW_X+10,y+3,selected ? C_WARN : UI_RGB(0xB0,0x8A,0x45));
      else
         icon_cart(ROW_X+10,y+3,selected ? C_ACCENT : C_FAINT);
      int max=ROW_W-42;
      menu_text(fit_font(&ui_font_body,names[idx],max),ROW_X+34,y,h,names[idx],
                selected ? C_INK : C_NOTE,max,false);
   }
   if (n>LIST_ROWS) {
      int track=LIST_ROWS*LIST_ROW_H-4, bar=track*LIST_ROWS/n;
      if (bar<12) bar=12;
      ui_rrect(UI_W-4,LIST_Y+(track-bar)*top/(n-LIST_ROWS),2,bar,1,C_RIM);
   }
   menu_frame(4,213,312,23,5,C_RIM,C_BG2);
   const char *hint=scr_browser_notice ? scr_browser_notice : "A or tap: open     B: back     START: quit";
   menu_text(&ui_font_small,10,213,23,hint,scr_browser_notice ? C_INK : C_NOTE,300,true);
}

int scr_browser_hit(int x, int y, int top, int n)
{
   if (x<ROW_X || x>=ROW_X+ROW_W || y<LIST_Y || y>=LIST_Y+LIST_ROWS*LIST_ROW_H)
      return -1;
   int offset=y-LIST_Y;
   int idx=top+offset/LIST_ROW_H;
   return idx<n && offset%LIST_ROW_H<LIST_ROW_H-2 ? idx : -1;
}

/* ---- in-game panel ---- */

void scr_hud(const ui_hud *h)
{
   char buf[48];
   int i;
   ui_clear(C_BG);
   menu_frame(4,3,312,30,5,C_RIM,C_BG2);
   menu_text(fit_font(&ui_font_bold,h->title,199),12,3,30,h->title,C_INK,199,false);
   menu_text(&ui_font_small,216,3,30,"gpSP 3D v" GPSP3D_VERSION,C_NOTE,92,true);

   /* speed card */
   menu_frame(8,40,148,70,6,C_RIM,C_PANEL);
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
   menu_frame(164,40,148,70,6,C_RIM,C_PANEL);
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

   if (h->show_stats) {
      int nstats=h->nstats>6 ? 6 : h->nstats;
      int row_h=h->warning ? 12 : 15;
      int label_w=0;
      for (i=0;i<nstats;++i) {
         int width=ui_text_w(&ui_font_small,h->stat_label[i]);
         if (width>label_w) label_w=width;
      }
      if (label_w>124) label_w=124;
      menu_frame(8,115,304,10+nstats*row_h,6,C_RIM,C_PANEL);
      for (i=0;i<nstats;++i) {
         int y=120+i*row_h, value_x=26+label_w;
         menu_text(&ui_font_small,17,y,row_h,h->stat_label[i],C_NOTE,label_w,false);
         menu_text(&ui_font_small,value_x,y,row_h,h->stat_value[i],C_INK,303-value_x,false);
      }
   }
   if (h->warning) {
      menu_frame(8,198,304,15,4,C_RIM,C_BG2);
      menu_text(&ui_font_small,14,198,15,h->warning,C_WARN,292,true);
   }
   menu_tile(8,218,304,18,0);
   menu_text(&ui_font_small,14,218,18,"Tap the screen for the menu",C_INK,292,true);
}

enum { DIALOG_ACTION_Y=198, DIALOG_ACTION_H=34, DIALOG_ACTION_X=16, DIALOG_ACTION_W=288,
       UPDATE_LATER_X=16, UPDATE_INSTALL_X=164, UPDATE_ACTION_W=140 };

static void message_card(const char *title, const char *body, bool actions)
{
   char lines[8][UI_LINE_BYTES];
   int count=wrap_lines(&ui_font_body,body,256,8,lines);
   int height=49+count*17;
   int top=((actions ? DIALOG_ACTION_Y-6 : UI_H)-height)/2;
   // An eight-line card fits below the top margin and above the action tiles.
   if (top<4) top=4;
   ui_clear(C_BG);
   menu_frame(16,top,288,height,7,C_RIM,C_PANEL);
   menu_tile(20,top+4,280,29,1);
   const ui_font *font=fit_font(&ui_font_title,title,266);
   menu_text(font,27,top+4,29,title,C_INK,266,true);
   for (int i=0;i<count;++i)
      menu_text(&ui_font_body,32,top+43+i*17,17,lines[i],C_NOTE,256,false);
}

static void dialog_action(int x, int w, const char *label, bool selected)
{
   menu_tile(x,DIALOG_ACTION_Y,w,DIALOG_ACTION_H,selected);
   const ui_font *font=fit_font(&ui_font_bold,label,w-12);
   menu_text(font,x+6,DIALOG_ACTION_Y,DIALOG_ACTION_H,label,C_INK,w-12,true);
}

void scr_message(const char *title, const char *body, const char *hint)
{
   message_card(title,body,hint && *hint);
   if (hint && *hint) dialog_action(DIALOG_ACTION_X,DIALOG_ACTION_W,hint,true);
}

bool scr_message_action_hit(int x, int y)
{
   return x>=DIALOG_ACTION_X && x<DIALOG_ACTION_X+DIALOG_ACTION_W &&
          y>=DIALOG_ACTION_Y && y<DIALOG_ACTION_Y+DIALOG_ACTION_H;
}

void scr_update_prompt(const char *version)
{
   message_card("Unbound Dual update",version,true);
   dialog_action(UPDATE_LATER_X,UPDATE_ACTION_W,"B  Later",false);
   dialog_action(UPDATE_INSTALL_X,UPDATE_ACTION_W,"A  Update",true);
}

enum ui_update_action scr_update_hit(int x, int y)
{
   if (y<DIALOG_ACTION_Y || y>=DIALOG_ACTION_Y+DIALOG_ACTION_H) return UI_UPDATE_NONE;
   if (x>=UPDATE_LATER_X && x<UPDATE_LATER_X+UPDATE_ACTION_W) return UI_UPDATE_LATER;
   if (x>=UPDATE_INSTALL_X && x<UPDATE_INSTALL_X+UPDATE_ACTION_W) return UI_UPDATE_INSTALL;
   return UI_UPDATE_NONE;
}

void scr_simple(const char *title)
{
#ifdef CP_ENABLED
   const char *app = "Unbound Dual";
#else
   const char *app = "gpSP 3D";
#endif
   scr_message(app,title,"Tap the screen for the menu");
}
