#include <jni.h>
#include <stdlib.h>
#include <stdio.h>
#include "game_api.h"

// Called only from the WebView bridge thread. Its Java owner closes the room on destroy.
JNIEXPORT jlong JNICALL Java_cn_jieguo_mobile_Engine_open(JNIEnv *env, jclass cls, jstring json) {
    (void)cls;
    GameRoom *r = calloc(1, sizeof *r);
    if (!r || !json) { free(r); return 0; }
    const char *s = (*env)->GetStringUTFChars(env,json,NULL);
    if (!s) {free(r); return 0;}
    int valid = game_level_load_json(s,&r->board[0]);
    (*env)->ReleaseStringUTFChars(env,json,s);
    if (!valid) { free(r); return 0; }
    r->mode=GAME_COOP;
    r->player_count=1;
    r->status=ROOM_PLAYING;
    r->deadline_at_ms=INT64_MAX;
    r->progress[0].last_animal=-1;
    return (jlong)(intptr_t)r;
}

JNIEXPORT jint JNICALL Java_cn_jieguo_mobile_Engine_play(JNIEnv *env, jclass cls, jlong ptr, jint index) {
    (void)env; (void)cls;
    GameRoom *r=(GameRoom *)(intptr_t)ptr;
    if (!r || index<0 || index>=r->board[0].count) return -1000;
    char action[32];
    snprintf(action,sizeof action,"%u-%u",(unsigned)r->sequence,(unsigned)r->progress[0].misses);
    GameActionReceipt receipt;
    MoveResult result=game_room_move(r,0,action,r->sequence,r->board[0].tiles[index].id,0,&receipt);
    if(result==MOVE_BLOCKED) return -1-receipt.blocker;
    return result==MOVE_REMOVED ? receipt.score : -1000;
}
JNIEXPORT void JNICALL Java_cn_jieguo_mobile_Engine_close(JNIEnv *env, jclass cls, jlong ptr) {
    (void)env; (void)cls;
    free((void *)(intptr_t)ptr);
}
