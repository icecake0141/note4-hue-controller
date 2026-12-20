#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { MAX_AREAS=16, MAX_SCENES=128, LABEL_BYTES=97 };
typedef struct {bool valid,on; int brightness;} area_state_t;
typedef struct { char id[37],service[37],name[LABEL_BYTES]; bool zone; } area_t;
typedef struct { char id[37],name[LABEL_BYTES]; int area; } scene_t;
typedef struct {
    int count,scenes;
    area_t area[MAX_AREAS];
    scene_t scene[MAX_SCENES];
} catalog_t;

// Published through the result queue. Each table is immutable until Deep Sleep.
extern catalog_t catalog;
static inline int scene_at(const catalog_t *c,int area,int ordinal){
    for(int i=0;i<c->scenes;i++)
        if(c->scene[i].area==area && ordinal--==0) return i;
    return -1;
}
static inline int scene_count(const catalog_t *c,int area){
    int n=0;
    for(int i=0;i<c->scenes;i++) n+=c->scene[i].area==area;
    return n;
}
