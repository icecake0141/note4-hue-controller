#include "ui.h"
#include <stdio.h>
#include <string.h>

catalog_t catalog;

static void show(const ui_t *v) {
    const light_t *l = &v->lamps[v->index];
    printf("\nLamp %d  %s  %d%%  ", v->index+1, l->on?"ON":"OFF", l->dim);
    switch (v->page) {
    case LIST: puts("List | u/d select, f toggle, F details"); break;
    case DETAIL: puts("Details | u/d dim, f toggle, U whites, F back"); break;
    case TEMP: printf("White %d K | u/d choose, f apply, U colors, F back\n",
                      temperatures[v->choice]); break;
    case COLOR: printf("Color %d | u/d choose, f apply, F back\n", v->choice+1); break;
    default: break;
    }
}

int main(void) {
    ui_t v = {.status=READY};
    for(int i=0;i<COUNT;i++)
        v.lamps[i]=(light_t){.valid=true,.color=true,.dim=50};
    puts("Offline demo | lowercase: tap, uppercase: hold, q: quit");
    for (;;) {
        show(&v);
        int c=getchar();
        if(c==EOF || c=='q') break;
        if(c=='\r' || c=='\n') continue;
        if(!c || !strchr("udfUF",c)) { puts("Unknown key"); continue; }
        unsigned key=c=='u'||c=='U'?UP:c=='d'?DOWN:FRONT;
        // This demo limits navigation to the six individual lights.
        if(v.page==LIST && key!=FRONT) {
            v.index=(v.index+(key==UP?COUNT-1:1))%COUNT;
            continue;
        }
        command_t cmd=handle_key(&v,key,c=='F'||c=='U');
        light_t *l=&v.lamps[cmd.index];
        switch(cmd.action) {
        case TOGGLE: l->on=!l->on; break;
        case BRIGHTER: case DARKER: l->dim=adjust(l->dim,cmd.action); break;
        case WHITE:
            l->mirek=1000000/temperatures[cmd.value];
            printf("Selected %d K\n",temperatures[cmd.value]); break;
        case TINT: printf("Selected color %d\n",cmd.value+1); break;
        default: break;
        }
    }
    return 0;
}
