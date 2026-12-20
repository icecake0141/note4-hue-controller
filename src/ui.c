#include "ui.h"
#include <string.h>

// Draw one Fisher-Yates step per new card. order[0] survives as the last card.
unsigned draw_card(deck_t *deck, uint32_t random_value) {
    _Static_assert(CARD_COUNT > 1 && CARD_COUNT <= UINT8_MAX, "Invalid deck size");
    unsigned n=deck->remaining;
    bool next_round=!n && deck->started;
    if (!n || n>CARD_COUNT) {
        unsigned last=deck->order[0];
        for(unsigned i=0;i<CARD_COUNT;i++) deck->order[i]=i;
        n=CARD_COUNT;
        deck->started=true;
        if(next_round && last<n) {
            deck->order[last]=n-1;
            deck->order[n-1]=last;
        }
    }
    // Exclude the previous round's last card only on the first draw.
    unsigned pool=next_round?n-1:n;
    unsigned pick=(uint64_t)random_value*pool >> 32;
    uint8_t card=deck->order[pick];
    deck->order[pick]=deck->order[n-1];
    deck->order[n-1]=card;
    deck->remaining=n-1;
    return deck->order[n-1];
}

int study_step(history_t *h, deck_t *deck, int direction, uint32_t seed) {
    if(direction<0 && h->pos) h->pos--;
    if(direction>0 && h->len) h->pos++;
    if(h->pos==h->len) {
        if(h->len==CARD_COUNT) {
            h->start=(h->start+1)%CARD_COUNT;
            h->pos--;
            h->len--;
        }
        h->ids[(h->start+h->len++)%CARD_COUNT]=draw_card(deck,seed);
    }
    return h->ids[(h->start+h->pos)%CARD_COUNT];
}

lamp_action_t group_action(const ui_t *v) {
    if(v->status!=READY) return NONE;
    bool any=false;
    for(int i=0;i<COUNT;i++) {
        if(!v->lamps[i].valid) return NONE;
        any |= v->lamps[i].on;
    }
    return any?ALL_OFF:ALL_ON;
}

bool low_battery(const ui_t *v) {
    return v->charge==0 && v->battery>=0 && v->battery<=20;
}

bool sleep_chord(unsigned held,int64_t now,int64_t *since) {
    if(held!=((1u<<UP)|(1u<<DOWN))) {*since=-1;return false;}
    if(*since<0) *since=now;
    return now-*since>=1000;
}

int battery_percent(int mv) {
    if (mv<=0 || mv>5000) return -1;
    int pct=(-mv*mv+9016*mv-19189000)/10000;
    return pct<0?0:pct>100?100:pct;
}

region_t dirty_region(const uint8_t *before,const uint8_t *after) {
    int left=50,right=0,top=300,bottom=0;
    for(int y=0;y<300;y++,before+=50,after+=50) {
        if(!memcmp(before,after,50))continue;
        int x=0;
        while(x<left && before[x]==after[x])x++;
        left=x;
        x=50;
        while(x>right && before[x-1]==after[x-1])x--;
        right=x;
        if(top==300)top=y;
        bottom=y+1;
    }
    if (!right) return (region_t){0};
    return (region_t){left*8,top,(right-left)*8,bottom-top};
}

const int temperatures[TEMP_COUNT]={2200,2700,3000,3500,4000,5000,6500};

int adjust(int level, lamp_action_t action) {
    int n=level+(action==BRIGHTER?10:-10);
    return n>100?100:n<1?1:n;
}

static int step_row(int row,int count,unsigned key){
    return count?(row+(key==UP?count-1:1))%count:0;
}
preferences_t defaults(void){
    return (preferences_t){1,{90,100,30,60,1,1,0}};
}
static const int steps[]={5,5,15,15,1,1,1};
static const int lower[]={0,0,15,15,0,0,0};
static const int upper[]={100,100,120,180,1,1,1};
bool valid_prefs(const preferences_t *p){
    if(p->version!=1)return false;
    for(int i=0;i<OPT_INFO;i++){
        int n=p->value[i];
        if(n<lower[i] || n>upper[i] || n%steps[i])return false;
    }
    return true;
}
int timeout_ms(const ui_t *v){
    return 1000*v->prefs.value[v->page==STUDY?OPT_STUDY:OPT_IDLE];
}
bool wake_voice(const ui_t *v){
    return v->prefs.value[OPT_SPEAK] && v->prefs.value[OPT_VOICE] && !v->muted;
}
// Returns true only for an explicit commit. The caller persists a candidate
// and replaces the live settings only after the storage operation succeeds.
bool preference_key(ui_t *v,unsigned key,bool held){
    int i=v->setting;
    if(v->page==DEVICE_INFO){
        if(key==FRONT)v->page=PREFS;
        else if(!held)v->draft=step_row(v->draft,3,key);
        return false;
    }
    v->save_failed=false;
    if(key==FRONT && held){
        if(v->editing)v->editing=false;
        else v->page=LIST;
    }else if(!held && key==FRONT){
        if(i==OPT_INFO){v->page=DEVICE_INFO;v->draft=0;}
        else if(v->editing){
            v->editing=false;
            return v->draft!=v->prefs.value[i];
        }else{
            v->editing=true;
            v->draft=v->prefs.value[i];
        }
    }else if(!held && v->editing){
        int val=v->draft+(key==UP?steps[i]:-steps[i]);
        v->draft=upper[i]==1?!v->draft:val<lower[i]?lower[i]:val>upper[i]?upper[i]:val;
    }else if(!held)v->setting=step_row(i,OPT_INFO+1,key);
    return false;
}

static command_t area_key(ui_t *v,unsigned key,bool held){
    command_t cmd={.index=v->area};
    if(v->status==SENDING || v->status==CONNECTING)return cmd;
    if(v->page==AREAS){
        if(!v->areas_loaded){
            if(key==FRONT && held)v->page=LIST;
            else if(key==FRONT)cmd.action=LOAD_AREAS;
        }else if(key!=FRONT){
            if(!held)v->area=step_row(v->area,catalog.count+1,key);
        }else if(v->area==catalog.count)v->page=LIST;
        else if(held){v->page=AREA_MENU;v->menu=0;}
        else cmd.action=AREA_TOGGLE;
        return cmd;
    }
    if(held && key==FRONT){
        v->page=v->page==AREA_MENU?AREAS:AREA_MENU;
        return cmd;
    }
    if(held)return cmd;
    if(v->page==AREA_MENU){
        if(key!=FRONT)v->menu=step_row(v->menu,2,key);
        else if(!v->menu){
            v->page=AREA_LEVEL;
            int level=v->groups[v->area].brightness;
            v->level=level>0 && level<=100?level:50;
        }else {
            v->page=SCENES;v->scene=0;
            if(!v->scenes_loaded)cmd.action=LOAD_SCENES;
        }
    }else if(v->page==AREA_LEVEL){
        if(key==FRONT){cmd.action=AREA_DIM;cmd.value=v->level;}
        else v->level=adjust(v->level,key==UP?BRIGHTER:DARKER);
    }else if(v->page==SCENES){
        if(!v->scenes_loaded){
            if(key==FRONT)cmd.action=LOAD_SCENES;
        }else{
            int n=scene_count(&catalog,v->area);
            if(key!=FRONT)v->scene=step_row(v->scene,n,key);
            else if(n){
                cmd.value=scene_at(&catalog,v->area,v->scene);
                if(cmd.value>=0)cmd.action=RECALL_SCENE;
            }
        }
    }
    return cmd;
}

command_t handle_key(ui_t *v, unsigned key, bool held) {
    command_t cmd={.index=v->index};
    if(v->page==PREFS || v->page==DEVICE_INFO)return cmd;
    if(v->status==CONNECTING && v->page!=STUDY){
        // Navigation only. Never defer a write until the connection completes.
        if(v->page==DETAIL && !(key==FRONT && held))return cmd;
        if(v->page==LIST && key==FRONT && !held && v->index!=STUDY_ROW && v->index!=PREF_ROW)return cmd;
    }
    if(v->page>=AREAS)return area_key(v,key,held);
    if(v->page==STUDY) {
        if(key==FRONT && held) v->page=LIST;
        return cmd;
    }
    if(v->page==LIST && key!=FRONT) {
        v->index=(v->index+(key==UP?MENU_ROWS-1:1))%MENU_ROWS;
        return cmd;
    }
    if((unsigned)v->index>=COUNT) {
        if(v->page==LIST && key==FRONT && !held) {
            if(v->index==GROUP_ROW) cmd.action=group_action(v);
            if(v->index==STUDY_ROW) v->page=STUDY;
            if(v->index==PREF_ROW){
                v->page=PREFS;v->setting=0;v->editing=false;v->save_failed=false;
            }
            if(v->index==AREA_ROW && (v->status==READY || v->status==ERROR_STATE)){
                v->page=AREAS;
                v->area=0;
                v->areas_loaded=false;
                cmd.action=LOAD_AREAS;
            }
        }
        return cmd;
    }
    light_t lamp=v->lamps[v->index];
    if (key==FRONT) {
        if (held) {
            v->page=v->page==LIST?DETAIL:v->page==DETAIL?LIST:DETAIL;
        } else if (v->page==TEMP || v->page==COLOR) {
            cmd.action=v->page==TEMP?WHITE:TINT;
            cmd.value=v->choice;
            if (v->page==COLOR) v->page=DETAIL;
        } else cmd.action=TOGGLE;
    } else if (held) {
        if (key==UP) {
            if (v->page==TEMP && lamp.color) {
                v->page=COLOR;
                v->choice=0;
            } else {
                v->page=TEMP;
                v->choice=3;
                if (lamp.mirek>0) {
                    int k=1000000/lamp.mirek;
                    v->choice=0;
                    while (v->choice<TEMP_COUNT-1 &&
                           2*k>temperatures[v->choice]+temperatures[v->choice+1]) ++v->choice;
                }
            }
        }
    } else if (v->page==DETAIL) {
        cmd.action=key==UP?BRIGHTER:DARKER;
    } else {
        int n=v->page==TEMP?TEMP_COUNT:COLORS;
        v->choice=(v->choice+(key==UP?1:n-1))%n;
    }
    return cmd;
}
