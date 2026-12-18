// Local WebAssembly entry point. Both the APK and offline HTML run this in a worker.
#include "creator.h"
#include "../game_api.h"
#include <stdlib.h>
#include <string.h>
#include "strokes.inc"

static unsigned char pixels[768*768];
static Grid ink;
static Board draft;
static GameRoom probe;
static int32_t packed[12 + GAME_MAX_ARROWS*3 + GAME_MAX_CELLS + 4*CREATOR_DETAIL_MAX + 2*CREATOR_OUTLINE_MAX];

unsigned char *input(void){ return pixels; }
int32_t *output(void){ return packed; }

// Copy the generated board to the game engine, then actually play its proposed solution.
static int verify(void) {
    memset(&probe,0,sizeof probe);
    probe.player_count=1;
    probe.mode=GAME_COOP; probe.status=ROOM_PLAYING; probe.deadline_at_ms=INT64_MAX;
    probe.progress[0].last_animal=-1;
    GameBoard *b=probe.board;
    b->rows=draft.grid.rows; b->columns=draft.grid.cols;
    b->version=draft.art.outline_count?CREATOR_MIXED_VERSION:1; b->rules_version=2;
    b->count=draft.count;
    if(b->count<2 || b->count>GAME_MAX_ARROWS)return 0;
    int n=6, openings=0;
    for(int i=0;i<b->count;i++){
        Arrow a=draft.arrow[i];
        if(a.len<1 || a.len>GAME_MAX_CELLS_PER_ARROW || b->cell_count+a.len>GAME_MAX_CELLS)return 0;
        GameTile *t=b->tiles+i;
        snprintf(t->id,sizeof t->id,"a%d",i);
        t->animal[0]='A'+a.animal;
        t->direction=a.dir; t->active=1;
        t->cell_start=b->cell_count;t->cell_count=a.len;
        packed[n++]=a.animal; packed[n++]=a.dir; packed[n++]=a.len;
        for(int k=0;k<a.len;k++){
            int p=draft.path[a.start+k];
            packed[n++]=p;
            b->cell_row[b->cell_count]=p/b->columns;
            b->cell_col[b->cell_count++]=p%b->columns;
        }
        t->row=b->cell_row[t->cell_start]; t->col=b->cell_col[t->cell_start];
        openings+=blocker(&draft,i)==-1;
    }
    if(openings<2)return 0;
    for(int i=0;i<b->count;i++){
        char *id=b->tiles[i].id;
        if(game_room_move(&probe,0,id,probe.sequence,id,i,NULL)!=MOVE_REMOVED)return 0;
    }
    if(!probe.progress->cleared)return 0;
    packed[0]=b->rows; packed[1]=b->columns; packed[2]=b->count; packed[3]=openings;
    packed[4]=draft.art.outline_count; packed[5]=draft.art.detail_count;
    for(int i=0;i<draft.art.outline_count;i++){
        packed[n++]=(int)(draft.art.outline[i].x*10);packed[n++]=(int)(draft.art.outline[i].y*10);
    }
    for(int i=0;i<draft.art.detail_count;i++){
        packed[n++]=(int)(draft.art.detail[i].a.x*10);packed[n++]=(int)(draft.art.detail[i].a.y*10);
        packed[n++]=(int)(draft.art.detail[i].b.x*10);packed[n++]=(int)(draft.art.detail[i].b.y*10);
    }
    return n;
}
int create_level(int w,int h,unsigned seed){
    if(w<8 || h<8 || w>768 || h>768)return -1;
    Result r=creator_recognize_adaptive(pixels,w,h,244,18,&ink,NULL);
    if(r!=OK)return -2;
    r=creator_generate_mixed(&ink,seed,&draft);
    int size=r==OK?verify():0;
    if(size)return size;
    CreatorSpacing space;
    for(int detail=192;detail>=48;detail/=2){
        if(recognize(pixels,w,h,detail,18,&ink)!=OK)continue;
        r=strokes(&ink,seed,&draft,&space);
        if(r==OK && (size=verify())>0)return size;
    }
    return -3;
}
