/* Wall-clock tap/hold recognition and simulation cadence. No SDL dependency. */
#ifndef DOOM_TIME_CONTROLS_H
#define DOOM_TIME_CONTROLS_H
#include <stdint.h>

enum { TIME_KEY_NONE, TIME_KEY_TAP, TIME_KEY_HOLD };
enum { TIME_KEY_HOLD_MS = 300 };
typedef struct { uint64_t pressed; int down, fired; } time_key_t;
static inline void TimeKeyCancel(time_key_t *key) { key->down=key->fired=0; }
static inline int TimeKeyPoll(time_key_t *key,uint64_t now,int allowed) {
    if(!allowed) { TimeKeyCancel(key); return TIME_KEY_NONE; }
    if(key->down&&!key->fired&&now>=key->pressed&&now-key->pressed>=TIME_KEY_HOLD_MS) {
        key->fired=1; return TIME_KEY_HOLD;
    }
    return TIME_KEY_NONE;
}
static inline int TimeKeyEvent(time_key_t *key,int down,uint64_t now,int allowed) {
    if(!allowed) { TimeKeyCancel(key); return TIME_KEY_NONE; }
    if(down) {
        if(!key->down) { key->down=1; key->fired=0; key->pressed=now; }
        return TIME_KEY_NONE;
    }
    if(!key->down) return TIME_KEY_NONE;
    int action=TimeKeyPoll(key,now,1);
    if(!key->fired) action=TIME_KEY_TAP;
    TimeKeyCancel(key);
    return action;
}

typedef struct { unsigned phase, divisor; } time_cadence_t;
static inline int TimeCadenceStep(time_cadence_t *clock,unsigned divisor) {
    if(divisor<1) divisor=1;
    if(clock->divisor!=divisor) { clock->phase=0; clock->divisor=divisor; }
    if(++clock->phase>=divisor) { clock->phase=0; return 1; }
    return 0;
}
/* Fractional rates such as 3/10, without a wall clock or floating-point drift.
   Keep the legacy integer cadence for recorded 1/4-speed replay inputs. */
static inline int TimeCadenceRatio(time_cadence_t *clock,unsigned numerator,unsigned denominator) {
    unsigned key=(denominator<<16)|numerator;
    if(clock->divisor!=key){clock->phase=0;clock->divisor=key;}
    clock->phase+=numerator;
    if(clock->phase>=denominator){clock->phase-=denominator;return 1;}
    return 0;
}
#endif
