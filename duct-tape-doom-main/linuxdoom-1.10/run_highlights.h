#pragma once
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    char title[36],line[80];
    int rank,tone,death,count,types[3];
} hl_card_t;
extern hl_card_t hl_cards[3];
extern int hl_count;
extern int (*HL_Enabled)(void);
extern int (*HL_Model)(int,int,float,int,int,int);
int HL_CanShow(void);
void HL_Reset(int loaded);
void HL_Tick(void);
void HL_Rewind(int dead);
void HL_Melee(void);
void HL_Shot(int weapon,int last);
void HL_End(void);
void HL_Spray(void *m);
void HL_Link(void *projectile);
void HL_Remove(void *actor);
void HL_Damage(void *target,void *inflictor,void *source,int damage);
void HL_Alert(void *actor);
void HL_Lock(void);
void HL_Splat(void);
void HL_Leap(void *actor);
void HL_Mortar(void *rocket);
int HL_Loaded(void);
void HL_Color(unsigned *pixels);
void HL_Build(void);
#ifdef __cplusplus
}
#endif
