// Unbound Dual touch navigation and PokeDaisy tab integration.
#include "vendor/pd_ui_internal.h"
#include "companion.h"
#include "dashboard.h"
#include <string.h>
const struct pd_game* ui_game;
bool cp_item_available(int item);
void cp_ui_init(struct pd_ui *ui,struct pd_settings *settings){
    memset(ui,0,sizeof(*ui));ui->settings=settings;ui->tab=PD_TAB_DASHBOARD;
    ui->dashboardBattery=ui->dashboardMinute=-1;
    ui->summarySlot=ui->bagSelected=ui->pressedId=ui->focusId=-1;
    ui->mapPage=ui->mapSel=ui->mapDungeon=-1;
    ui->handheldParty=true;
}
bool ui_summary_learn(struct pd_ui* ui){(void)ui;return false;}
bool pd_ui_back(struct pd_ui*ui){
    if(ui->summarySlot>=0){ui->summarySlot=-1;return true;}
    if(ui->overlay!=PD_OVERLAY_NONE){ui->overlay=PD_OVERLAY_NONE;return true;}return false;
}
/* These labels follow the ROM and are literal in the interface catalogue. */
const char *cp_cube_label(const struct pd_game *game)
{
    if (game->language == 'S') return "CUBO";
    if (game->language == 'R') return "КУБ";
    return "CUBE";
}
void cp_ui_draw(struct pd_ui *ui,struct pd_canvas*c,const struct pd_game*g,const struct pd_snapshot*s,const char *notice){
    ui_game=g;ui->drawn=s;ui->drawnGame=g;ui->hitCount=0;
    if(ui->tab==PD_TAB_DASHBOARD){
        cp_dashboard_draw(ui,c,g,s);
        return;
    }
    if(ui->tab==PD_TAB_BAG){
        struct pd_host_info host={.itemCanUse=cp_item_available};
        struct pd_canvas cube=*c;
        if (notice && !ui->itemPicking) cube.h=cube.cy1=211;
        cp_cube_draw(ui,&cube,g,s,&host);
        if (cube.h!=c->h) {
            pd_fill(c,0,211,c->w,c->h-211,0x10192e);
            pd_round_rect(c,4,215,312,21,4,0x202d45);
            pd_text_fit_center(c,8,pd_text_ink_y(215,21,notice),304,notice,0xffffff,PD_NO_SHADOW);
        }
        return;
    }
    pd_backdrop(c);
    struct pd_canvas content=*c;content.h=208;content.cy1=208;
    struct pd_host_info host={.itemCanUse=cp_item_available};
    if(ui->overlay==PD_OVERLAY_PLACES)ui_places_overlay(ui,c,g);
    else if(ui->tab==PD_TAB_PARTY)ui_party_tab(ui,&content,g,s,&host);
    else if(ui->tab==PD_TAB_CARD)ui_card_tab(ui,&content,g,s);
    else if(ui->tab==PD_TAB_DEX)cp_dex_draw(ui,&content,g,s);
    else ui_map_tab(ui,&content,g,s,&host);
    cp_dashboard_nav(ui,c,g);
}
static void activate(struct pd_ui*ui,int id){
    if(ui->tab==PD_TAB_BAG && (id==HIT_BAG_USE || ui->itemPicking) && ui_bag_act(ui,id,ui->drawn))
        return;
    switch(id) {
    case CP_HIT_HOME: ui->tab=PD_TAB_DASHBOARD; break;
    case CP_HIT_PARTY: ui->tab=PD_TAB_PARTY; break;
    case CP_HIT_CUBE: ui->tab=PD_TAB_BAG; break;
    case CP_HIT_MAP: ui->tab=PD_TAB_MAP; break;
    case CP_HIT_INFO: ui->tab=PD_TAB_CARD; break;
    case CP_HIT_DEX: ui->tab=PD_TAB_DEX; break;
    default:
        if(ui->tab==PD_TAB_DEX && cp_dex_touch(ui,id)) return;
        if(id>=HIT_SLOT&&id<HIT_SLOT+PD_PARTY_SIZE && ui->tab==PD_TAB_DASHBOARD)
            ui->tab=PD_TAB_PARTY;
        goto tab_action;
    }
    ui->itemPicking=false;
    ui->overlay=PD_OVERLAY_NONE;
    ui->summarySlot=-1;
    return;
tab_action:
    if(id==HIT_BACK){pd_ui_back(ui);return;}
    if(id>=HIT_SLOT&&id<HIT_SLOT+6){ui->summarySlot=id-HIT_SLOT;ui->summaryStats=ui->summaryInfo=false;return;}
    if(id>=HIT_SUMMARY_MON&&id<HIT_SUMMARY_MON+6){ui->summarySlot=id-HIT_SUMMARY_MON;return;}
    if(id==HIT_SUMMARY_STATS){ui->summaryStats=!ui->summaryStats;ui->summaryInfo=false;return;}
    if(id==HIT_SUMMARY_INFO){ui->summaryInfo=!ui->summaryInfo;ui->summaryStats=false;return;}
    if(id>=HIT_BAG_TAB&&id<HIT_BAG_LIST){ui->bagPocket=id-HIT_BAG_TAB;ui->bagSelected=-1;ui->bagScroll=0;return;}
    if(id>=HIT_BAG_ROW&&id<HIT_BAG_ROW_END){ui->bagSelected=id-HIT_BAG_ROW;return;}
    if(id==HIT_BAG_SORT){pd_ui_bag_cycle_sort(ui);return;}
    if(ui->tab==PD_TAB_MAP)ui_map_act(ui,id);
    if(ui->tab==PD_TAB_CARD)ui_card_act(ui,id);
    ui->action=PD_ACTION_NONE; // No host mutation API exists.
}
bool cp_ui_touch(struct pd_ui*ui,int phase,int x,int y){
    int id=-1;bool scroll=false;
    for(int i=ui->hitCount-1;i>=0;--i){const struct pd_hit*h=&ui->hits[i];if(x>=h->x&&x<h->x+h->w&&y>=h->y&&y<h->y+h->h){id=h->id;scroll=h->scroll;break;}}
    if(phase==2){if(!ui->touching)return false;ui->touching=false;
        if(id!=ui->pressedId) id=-1;
        ui->pressedId=-1;
        if(ui->barDragging){ui->barDragging=false;ui->dragging=false;return false;}
        if(!ui->dragging&&id==CP_HIT_MENU)return true;
        if(ui->dragging && ui->touchScroll && ui->tab==PD_TAB_DEX && !ui->dexOpen) {
            int movement=ui->touchLastY-ui->touchY0;
            if(movement>20) cp_dex_touch(ui,HIT_DEX_PREV);
            else if(movement<-20) cp_dex_touch(ui,HIT_DEX_NEXT);
        }
        if(!ui->dragging)activate(ui,id);ui->dragging=false;return false;}
    if(!ui->touching){ui->touching=true;ui->dragging=false;ui->touchScroll=scroll;ui->touchX0=x;ui->touchY0=ui->touchLastY=y;ui->pressedId=id;ui->barDragging=id==HIT_SCROLL_BAR;}
    else{
        int *scroll_target=ui->overlay==PD_OVERLAY_PLACES?&ui->placesScroll:ui->tab==PD_TAB_BAG?&ui->bagScroll:NULL;
        if(ui->barDragging){int span=ui->barH-ui->barThumb;
            if(scroll_target&&span>0)*scroll_target=ui_clamp_scroll((y-ui->barY-ui->barThumb/2)*ui->barMax/span,ui->barMax,0);
            ui->touchLastY=y;ui->dragging=true;return false;}
        if(ui->touchScroll&&(y-ui->touchY0>5||ui->touchY0-y>5))ui->dragging=true;
        if(ui->dragging&&scroll_target){*scroll_target-=y-ui->touchLastY;if(ui->tab==PD_TAB_BAG)*scroll_target=ui_clamp_scroll(*scroll_target,ui->barMax,0);else if(*scroll_target<0)*scroll_target=0;}
        if(id!=ui->pressedId)ui->pressedId=-1;
        ui->touchLastY=y;
    }return false;
}
