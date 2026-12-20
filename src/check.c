#include "ui.h"
#include <assert.h>
#include <stdio.h>

catalog_t catalog;

int main(void) {
    buttons_t b;
    event_t events[KEY_COUNT];
    buttons_init(&b,0,0);
    buttons_scan(&b,0,50,events);
    buttons_scan(&b,1,100,events);
    assert(buttons_scan(&b,1,150,events)==1 && events[0].action==PRESS);
    assert(buttons_scan(&b,1,1000,events)==1 && events[0].action==LONG_PRESS);
    ui_t v={.status=READY,.prefs=defaults()};
    assert(group_action(&v)==NONE);
    for(int i=0;i<COUNT;i++) v.lamps[i].valid=true;
    assert(group_action(&v)==ALL_ON);
    v.lamps[0].on=true;
    assert(group_action(&v)==ALL_OFF);
    v.status=CONNECTING;
    assert(group_action(&v)==NONE && handle_key(&v,FRONT,false).action==NONE);
    v.status=READY;
    assert(handle_key(&v,FRONT,false).action==TOGGLE);
    handle_key(&v,FRONT,true);
    assert(v.page==DETAIL && handle_key(&v,UP,false).action==BRIGHTER);
    assert(adjust(95,BRIGHTER)==100 && adjust(5,DARKER)==1);
    handle_key(&v,UP,true);
    assert(v.page==TEMP && handle_key(&v,FRONT,false).action==WHITE);
    v.lamps[0].color=true;
    handle_key(&v,UP,true);
    assert(v.page==COLOR && handle_key(&v,FRONT,false).action==TINT);
    v.page=LIST;
    v.index=AREA_ROW;
    assert(handle_key(&v,FRONT,false).action==LOAD_AREAS);
    catalog.count=1;
    catalog.scenes=1;
    v.areas_loaded=true;
    handle_key(&v,FRONT,true);
    handle_key(&v,DOWN,false);
    assert(handle_key(&v,FRONT,false).action==LOAD_SCENES);
    v.scenes_loaded=true;
    assert(handle_key(&v,FRONT,false).action==RECALL_SCENE);
    assert(valid_prefs(&v.prefs) && timeout_ms(&v)==30000);
    deck_t deck={0};
    bool seen[CARD_COUNT]={0};
    for(unsigned i=0;i<CARD_COUNT;i++) {
        unsigned id=draw_card(&deck,1234567u*i);
        assert(id<CARD_COUNT && !seen[id]);
        seen[id]=true;
    }
    puts("Checks passed");
}
