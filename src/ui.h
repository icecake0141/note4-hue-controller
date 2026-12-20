#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "buttons.h"
#include "areas.h"

enum { CARD_COUNT=100, COUNT=6, GROUP_ROW=COUNT, STUDY_ROW, AREA_ROW, PREF_ROW, MENU_ROWS, FRAME=15000, TEMP_COUNT=7, COLORS=6 };
typedef struct { uint8_t order[CARD_COUNT], remaining; bool started; } deck_t;
unsigned draw_card(deck_t *deck, uint32_t random_value);
typedef enum { LIST, DETAIL, TEMP, COLOR, STUDY, PREFS, DEVICE_INFO, AREAS, AREA_MENU, AREA_LEVEL, SCENES } page_t;
typedef enum { WAIT, CONNECTING, READY, SENDING, ERROR_STATE, SLEEPING } status_t;
typedef enum { NONE, TOGGLE, BRIGHTER, DARKER, WHITE, TINT, ALL_OFF, ALL_ON, LOAD_AREAS, LOAD_SCENES, AREA_TOGGLE, AREA_DIM, RECALL_SCENE } lamp_action_t;
typedef struct {
    bool on, color, valid;
    int dim, mirek;
} light_t;
enum { OPT_CUE, OPT_VOICE, OPT_IDLE, OPT_STUDY, OPT_SPEAK, OPT_ECO, OPT_REFRESH, OPT_INFO };
typedef struct { uint8_t version, value[OPT_INFO]; } preferences_t;
typedef struct { int setup,link,dhcp,tls,fetch,ready; } timing_t;
typedef struct {
    uint32_t free_bytes[2], minimum[2], largest[2], boots, active_s;
    int mv,rssi;
} diagnostics_t;
typedef struct {
    diagnostics_t diag;
    uint8_t prev_card,next_card;
    preferences_t prefs;
    timing_t timing;
    int setting,draft;
    bool editing,save_failed;
    light_t lamps[COUNT];
    int index, choice;
    area_state_t groups[MAX_AREAS];
    int area,menu,scene,level;
    bool areas_loaded,scenes_loaded;
    page_t page;
    status_t status;
    int card,charge;
    bool muted;
    int month,day,hour,minute,battery;
} ui_t;
typedef struct { uint8_t ids[CARD_COUNT]; unsigned start,len,pos; } history_t;
int study_step(history_t *h, deck_t *deck, int direction, uint32_t seed);
lamp_action_t group_action(const ui_t *v);
typedef struct { int left,top,width,height; } region_t;
region_t dirty_region(const uint8_t *before,const uint8_t *after);
bool low_battery(const ui_t *v);
bool sleep_chord(unsigned held,int64_t now,int64_t *since);
int battery_percent(int mv);
typedef struct { int index; lamp_action_t action; int value; } command_t;
extern const int temperatures[TEMP_COUNT];
command_t handle_key(ui_t *v, unsigned key, bool held);
int adjust(int level, lamp_action_t action);
preferences_t defaults(void);
bool valid_prefs(const preferences_t *prefs);
bool preference_key(ui_t *v,unsigned key,bool held);
int timeout_ms(const ui_t *v);
bool wake_voice(const ui_t *v);
void paint(uint8_t *frame, const ui_t *v);
