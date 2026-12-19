// End-to-end decoder + read-only UI fixtures; test-only state initialization
// avoids pretending a copyrighted ROM is present. No production hash bypass.
#include "../vendor/pd_game.c"
#include "../companion.c"
#include "../readonly_ui.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char ew[262144], iw[32768],saved_ew[262144],saved_iw[32768];
static uint16_t output[320*240];
static bool fixture_read(void*ctx,uint32_t a,void*out,size_t n){
 (void)ctx;if(a>=0x02000000&&a<=0x02040000&&n<=0x02040000-a){memcpy(out,ew+a-0x02000000,n);return true;}
 if(a>=0x03000000&&a<=0x03008000&&n<=0x03008000-a){memcpy(out,iw+a-0x03000000,n);return true;}return false;
}
static void load_bytes(const char*root,const char*fixture,const char*part,void*out,size_t n){char p[1024];snprintf(p,sizeof(p),"%s/%s/%s.bin",root,fixture,part);FILE*f=fopen(p,"rb");assert(f);assert(fread(out,1,n,f)==n);fclose(f);}
static void tap_id(int id){
 for(int i=0;i<S->ui.hitCount;++i)if(S->ui.hits[i].id==id){int x=S->ui.hits[i].x+S->ui.hits[i].w/2,y=S->ui.hits[i].y+S->ui.hits[i].h/2;companion_touch(0,x,y);assert(!companion_touch(2,x,y));return;}
 fprintf(stderr,"missing hit %d\n",id);abort();
}
static void image(const char*root,const char*name){char path[1024];snprintf(path,sizeof(path),"%s/%s.ppm",root,name);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n320 240\n255\n");for(int i=0;i<320*240;++i){uint16_t c=output[i];unsigned char b[3]={(c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31};fwrite(b,1,3,f);}fclose(f);}
static void check_cube_pocket_alignment(void)
{
    const uint16_t ink = ((0xe7edf9u >> 19) << 11) | (((0xe7edf9u >> 10) & 63) << 5) | ((0xe7edf9u >> 3) & 31);
    enum ud_language original = ud_language_get();
    for (int language = UD_ENGLISH; language < UD_LANGUAGE_COUNT; ++language) {
        ud_language_set(language);
        companion_draw(output);
        int pockets = 0;
        for (int i = 0; i < S->ui.hitCount; ++i) {
            const struct pd_hit* h = &S->ui.hits[i];
            if (h->id < HIT_BAG_TAB || h->id >= HIT_BAG_LIST) continue;
            int first = h->h, last = -1;
            for (int y = 0; y < h->h; ++y) {
                for (int x = 8; x < h->w - 8; ++x) {
                    if (output[(h->y+y)*320+h->x+x] != ink) continue;
                    if (y < first) first = y;
                    last = y;
                }
            }
            assert(last >= first);
            assert(abs(first - (h->h-1-last)) <= 1);
            ++pockets;
        }
        assert(pockets > 1);
    }
    ud_language_set(original);
    puts("Cube: visible pocket labels centered vertically in English, Spanish and Russian");
}

static void check_bag_partial_draw(void) {
 struct pd_snapshot saved=S->snap;
 memset(S->snap.bag,0,sizeof(S->snap.bag));S->snap.bagOk=true;
 S->snap.bag[PD_POCKET_ITEMS].count=80;
 for(int i=0;i<80;i++)S->snap.bag[PD_POCKET_ITEMS].items[i]=(struct pd_item){i+1,i+1};
 static uint16_t partial[320*240];
 for(int details=0;details<2;details++){
  S->ui.bagSelected=details?0:-1;S->ui.bagScroll=0;
  companion_draw(output);
  int x=0,y=0;
  for(int i=0;i<S->ui.hitCount;i++)if(S->ui.hits[i].id==HIT_BAG_LIST){
   x=S->ui.hits[i].x+30;y=S->ui.hits[i].y+S->ui.hits[i].h-20;break;
  }
  assert(x>0&&y>40);
  companion_touch(0,x,y);companion_draw(output);
  companion_touch(1,x,y-29);assert(S->ui.bagScroll>0);
  int rect[4];assert(companion_draw_bag_scroll(output,rect));
  assert(rect[2]<320&&rect[3]<208);
  memcpy(partial,output,sizeof(partial));
  companion_draw(output);assert(!memcmp(partial,output,sizeof(partial)));
  companion_touch(1,x,y-29);assert(!companion_draw_bag_scroll(output,rect));
  companion_touch(2,x,y-29);
 }
 S->snap=saved;S->ui.bagSelected=-1;S->ui.bagScroll=0;
 puts("Bag: partial scroll matches full rendering with and without item details");
}
static bool item_fixture_rom(void*ctx,uint32_t a,void*out,size_t n){
 (void)ctx;
 uint32_t base=S->game.cfg->itemDescs->base;
 if(n!=32||a!=base+13*44)return false;
 unsigned char record[32]={0};
 record[14]=13;record[28]=0xe1;record[29]=0x16;record[30]=0x0a;record[31]=0x08;
 memcpy(out,record,sizeof(record));
 return true;
}
static bool guest_ready(void){return true;}
static bool guest_committed;
static int guest_calls;
static bool item_guest_call(uint32_t address,const uint32_t args[4],uint32_t*result,bool query){
 const struct pd_config*cfg=S->game.cfg;
 guest_calls++;
 if(address==cfg->fieldLocked){assert(query);*result=0;}
 else if(address==cfg->fieldCheckBag){assert(query&&args[0]==13&&args[1]==1);*result=1;}
 else if(address==cfg->fieldRemoveBag){assert(!query&&args[0]==13&&args[1]==1);*result=1;}
 else {assert(args[0]==cfg->playerParty&&args[1]==13);*result=0;}
 return true;
}
static void guest_finish(bool commit){guest_committed=commit;}
static const struct pd_hit* find_hit(int id)
{
    for (int i=0; i<S->ui.hitCount; ++i)
        if (S->ui.hits[i].id==id) return &S->ui.hits[i];
    return NULL;
}

static void check_cube_action_layout(void)
{
    const uint16_t ink=((0xf1f5ffu>>19)<<11)|(((0xf1f5ffu>>10)&63)<<5)|((0xf1f5ffu>>3)&31);
    enum ud_language original=ud_language_get();
    companion_options(true,false);
    for (int language=UD_ENGLISH; language<UD_LANGUAGE_COUNT; ++language) {
        ud_language_set(language);
        companion_draw(output);
        const struct pd_hit* use=find_hit(HIT_BAG_USE);
        assert(use && use->h==28 && use->w>=58);
        int first=use->h,last=-1;
        for (int y=0; y<use->h; ++y) {
            for (int x=3; x<use->w-3; ++x) {
                if (output[(use->y+y)*320+use->x+x]!=ink) continue;
                if (y<first) first=y;
                last=y;
            }
        }
        assert(last>=first && abs(first-(use->h-1-last))<=1);
    }
    ud_language_set(original);
    S->item_notice="Item used.";
    companion_draw(output);
    const struct pd_hit* use=find_hit(HIT_BAG_USE);
    assert(use && use->y+use->h<=211);
    companion_touch(0,use->x+use->w/2,use->y+use->h/2);
    companion_touch(2,5,215);
    assert(!S->ui.itemPicking);
    S->item_notice=NULL;
    companion_draw(output);
    tap_id(HIT_BAG_USE);
    assert(S->ui.itemPicking);
    S->ui.itemMoveSlot=0;
    S->ui.itemSlots[0].moves[0]=true;
    companion_draw(output);
    assert(!find_hit(HIT_ITEM_SLOT) && find_hit(HIT_ITEM_MOVE) && find_hit(HIT_ITEM_CANCEL));
    tap_id(HIT_ITEM_CANCEL);
    assert(S->ui.itemPicking && S->ui.itemMoveSlot<0);
    companion_draw(output);
    tap_id(HIT_ITEM_CANCEL);
    companion_options(false,false);
    puts("Cube: Use ink centered in three languages; feedback and PP modal preserve touch targets");
}

static void check_bag_item_touch(void){
 const struct companion_guest fake={guest_ready,guest_ready,item_guest_call,guest_finish};
 companion_item_bind(&fake);
 S->game.romRead=item_fixture_rom;S->item_profile=true;
 S->ui.bagSelected=0;companion_draw(output);
 check_cube_action_layout();
 companion_draw(output);
 tap_id(HIT_BAG_USE);assert(S->ui.itemPicking);
 companion_draw(output);tap_id(HIT_ITEM_CANCEL);
 assert(!S->ui.itemPicking&&!S->item_request.frames);
 companion_draw(output);tap_id(HIT_BAG_USE);companion_draw(output);
 tap_id(HIT_ITEM_SLOT);
 assert(S->item_request.frames&&guest_calls==0);
 assert(companion_item_tick());
 assert(guest_calls==0);
 companion_item_at_wait();
 assert(!S->item_request.frames&&guest_committed&&guest_calls==5);
 assert(!companion_item_tick());companion_item_at_wait();assert(guest_calls==5);
 companion_item_cancel();S->ui.bagSelected=-1;S->game.romRead=NULL;
 companion_item_bind(NULL);
 puts("Bag: touch, cancel, single queued application and commit passed");
}
static bool battle_item_fixture_rom(void *ctx, uint32_t address, void *out, size_t size)
{
    (void)ctx;
    if (size != 40 || address != S->game.cfg->itemDescs->base + 13 * 44)
        return false;
    uint8_t potion[40] = {[14] = 13, [26] = 1, [32] = 1, [36] = 0xbd, [37] = 0x1f, [38] = 0x0a, [39] = 0x08};
    memcpy(out, potion, sizeof(potion));
    return true;
}
static void check_battle_cube_touch(void)
{
    struct pd_snapshot saved = S->snap;
    S->game.romRead = battle_item_fixture_rom;
    S->battle_profile = true;
    assert(S->snap.inBattle);
    S->snap.bag[PD_POCKET_ITEMS].count = 1;
    S->snap.bag[PD_POCKET_ITEMS].items[0] = (struct pd_item){13, 1};
    S->ui.bagSelected = 0;
    companion_draw(output);
    tap_id(HIT_BAG_USE);
    assert(S->battle_cube.result == CUBE_RUNNING && !S->ui.itemPicking);
    assert(!companion_item_tick());  // battle use must take the input path
    assert(companion_battle_cube_tick(false) == CUBE_RIGHT);
    assert(companion_battle_cube_tick(true) == CUBE_NO_KEY);
    assert(companion_battle_cube_tick(false) == CUBE_NO_KEY);
    tap_id(HIT_BAG_USE);
    assert(S->battle_cube.result == CUBE_RUNNING);
    companion_item_cancel();
    assert(companion_battle_cube_tick(false) == CUBE_NO_KEY);
    S->battle_profile = false;
    S->game.romRead = NULL;
    S->ui.bagSelected = -1;
    S->snap = saved;
    puts("Battle Cube: Use queues native input, physical input and menu cancel the request");
}

int main(int argc,char**argv){assert(argc==3);const char*fixtures[]={"unbound","unbound_battle"};
 for(int f=0;f<2;++f){
  load_bytes(argv[1],fixtures[f],"ewram",ew,sizeof(ew));load_bytes(argv[1],fixtures[f],"iwram",iw,sizeof(iw));memcpy(saved_ew,ew,sizeof(ew));memcpy(saved_iw,iw,sizeof(iw));
  companion_close();S=cp_calloc(1,sizeof(*S));assert(S);
  S->game.kind=PD_GAME_FIRERED;S->game.cfg=&PD_CONFIG_UNBOUND;S->game.guide=PD_GUIDE_UNBOUND;S->game.language='E';S->game.shinyBelow=16;S->game.loadId=f+1;
  strcpy(S->game.code,"BPRE");strcpy(S->game.sha1,"b4776b82a4c7915d0fadeaa27e013523f99dfd94");S->game.entry=pd_game_entry_for(S->game.sha1);assert(S->game.entry);overlay(&S->game,S->game.entry->fieldCfg);
  assert(!strcmp(cp_cube_label(&S->game), "CUBE"));
  pd_settings_defaults(&S->settings);pd_look_apply(&S->game,&S->settings);cp_ui_init(&S->ui,&S->settings);S->read=fixture_read;S->interval=200;
#ifdef COMPANION_NATIVE
  S->detail=-1;
#endif
  supported=true;S->dirty=true;
  assert(companion_update(1));assert(S->snap.partyCount==1);assert(S->snap.party[0].species==496);assert(S->snap.party[0].level==11);assert(S->snap.party[0].hp==34);
  assert(companion_dashboard_open());
  companion_options(true,false); // the dashboard/dex goldens below are the dark theme
  companion_dashboard_battery(100,false);
  companion_dashboard_clock(23,59);
  assert(S->ui.dashboardMinute==1439);
  companion_draw(output);
  companion_dashboard_clock(23,59);
  assert(!S->dirty);
  companion_dashboard_clock(24,0);
  assert(!S->dirty);
  companion_dashboard_clock(0,0);
  assert(S->dirty && S->ui.dashboardMinute==0);
  companion_draw(output);if(!f)image(argv[2],"dashboard");
  for(int i=0;i<S->ui.hitCount;++i) {
   struct pd_hit hit=S->ui.hits[i];
   assert(hit.y<163 || hit.y>=201 || hit.x+hit.w<=215);
  }
  tap_id(CP_HIT_DEX);assert(S->ui.tab==PD_TAB_DEX);companion_draw(output);if(!f)image(argv[2],"dex");
  companion_options(false,false);
  tap_id(CP_HIT_HOME);assert(companion_dashboard_open());companion_draw(output);
  tap_id(CP_HIT_MAP);assert(S->ui.tab==PD_TAB_MAP);companion_draw(output);
  tap_id(CP_HIT_HOME);assert(companion_dashboard_open());companion_draw(output);
  assert(!companion_update(2));
  if(f){
   // During a battle animation (no controller waiting for input) the update
   // must skip the full snapshot instead of reading the whole game state.
   uint32_t off=S->game.cfg->battlerControllerFuncs-0x03000000;
   uint8_t saved[16];memcpy(saved,iw+off,sizeof(saved));
   memset(iw+off,0xFF,sizeof(saved)); // unmatched controllers -> PD_BATTLE_BUSY
   S->snap.battleState=PD_BATTLE_BUSY;S->next=0;
   int hp=S->snap.party[0].hp;
   assert(!companion_update(10000000));
   assert(S->snap.party[0].hp==hp&&S->next==10000000ULL+200000ULL);
   memcpy(iw+off,saved,sizeof(saved));
   S->snap.battleState=PD_BATTLE_ACTION;S->next=0;
   companion_update(10000001); // full snapshot resumes once input is awaited
   puts("Battle busy: snapshot skipped during battle animations");
  }
  // Regression: a running VBlank counter and unrelated save data must
  // not redraw the party, but changes to HP/moves must remain visible.
  struct pd_snapshot changed=S->snap;
  ++changed.frame;++changed.playMinutes;++changed.gameStats[0];changed.flags[0]^=1;
  assert(!visible_changed(&S->snap,&changed,PD_TAB_PARTY));
  assert(!visible_changed(&S->snap,&changed,PD_TAB_BAG));
  assert(!visible_changed(&S->snap,&changed,PD_TAB_MAP));
  --changed.party[0].hp;assert(visible_changed(&S->snap,&changed,PD_TAB_PARTY));
  assert(!visible_changed(&S->snap,&changed,PD_TAB_BAG));
  changed=S->snap;changed.bag[0].items[0].quantity^=1;assert(visible_changed(&S->snap,&changed,PD_TAB_BAG));
  changed=S->snap;++changed.x;assert(visible_changed(&S->snap,&changed,PD_TAB_MAP));
  tap_id(HIT_SLOT);assert(S->ui.summarySlot==0);companion_draw(output);if(!f)image(argv[2],"summary");
  for(int i=0;i<S->ui.hitCount;++i){int id=S->ui.hits[i].id;assert(id!=HIT_BAG_USE&&id!=HIT_BAG_GIVE&&id!=HIT_SUMMARY_TAKE&&id!=HIT_SUMMARY_PC&&id!=HIT_MAP_FLY&&id!=HIT_MAP_TAKE_OFF);}
  tap_id(9001);companion_draw(output);if(!f)image(argv[2],"bag");assert(S->ui.tab==PD_TAB_BAG);assert(companion_bag_open());
  check_bag_partial_draw();
  companion_options(true,false);
  check_cube_pocket_alignment();
  check_bag_partial_draw();
  companion_options(false,false);
  if(!f)check_bag_item_touch();
  else check_battle_cube_touch();
  companion_draw(output);
#ifdef COMPANION_NATIVE
  if(S->snap.bag[0].count){tap_id(9200);companion_draw(output);if(!f)image(argv[2],"item");tap_id(9104);companion_draw(output);}
#endif
  for(int i=0;i<S->ui.hitCount;++i){
   struct pd_hit hit=S->ui.hits[i];
   assert(hit.id<CP_HIT_PARTY || hit.id>CP_HIT_DEX || hit.id==CP_HIT_HOME);
   if(hit.id==CP_HIT_HOME)assert(hit.y<30);
  }
  tap_id(CP_HIT_HOME);assert(companion_dashboard_open());companion_draw(output);
  tap_id(CP_HIT_MAP);companion_draw(output);if(!f)image(argv[2],"map-no-rom");assert(S->ui.tab==PD_TAB_MAP);assert(!companion_bag_open());
  tap_id(9003);assert(S->ui.tab==PD_TAB_CARD);companion_draw(output);
  struct pd_card_info card;assert(pd_card_info(&S->game,&S->snap,&card));
  assert(card.style==PD_CARD_UNBOUND);assert(card.trainerId==S->snap.trainerId);
  assert(ui_card_act(&S->ui,HIT_CARD)&&S->ui.cardBack);
  companion_options(true,false);assert(S->settings.darkMode&&pd_dark&&!cp_bottom_smooth);
  companion_draw(output);if(!f)image(argv[2],"card-no-rom");
  tap_id(9000);companion_draw(output);uint16_t light[320*240];memcpy(light,output,sizeof(light));
  companion_options(false,true);companion_draw(output);assert(!S->settings.darkMode&&!pd_dark&&cp_bottom_smooth);assert(memcmp(light,output,sizeof(light)));
  if(!f)image(argv[2],"party-light");
  companion_options(true,false);companion_draw(output);if(!f)image(argv[2],"party-dark");
  companion_touch(0,288,224);assert(companion_touch(2,288,224));
  companion_feedback(4001);assert(companion_interval_ms()==500);companion_feedback(4001);assert(companion_interval_ms()==1000);
  assert(companion_memory()<2u*1024u*1024u);
  assert(!memcmp(ew,saved_ew,sizeof(ew)));assert(!memcmp(iw,saved_iw,sizeof(iw)));
  printf("%s: party=%d HP=%d/%d, read-only touch/menu PASS, memory=%zu\n",fixtures[f],S->snap.partyCount,S->snap.party[0].hp,S->snap.party[0].maxHp,companion_memory());
  companion_close();assert(cp_memory_used()==0);
 }
 return 0;
}
