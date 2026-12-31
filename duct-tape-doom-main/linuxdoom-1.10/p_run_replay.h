#ifndef DOOM_RUN_REPLAY_H
#define DOOM_RUN_REPLAY_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void RunReplay_Record(void);
void RunReplay_Stop(void);
void RunReplay_PlayLatest(void);
void RunReplay_PlayFile(const char *path);
int RunReplay_Recording(void);
int RunReplay_Playing(void);
int RunReplay_Service(void);
int RunReplay_BeforeTick(void);
void RunReplay_AfterTick(void);
void RunReplay_Loaded(void);
size_t RunReplay_Cursor(void);
void RunReplay_Branch(size_t cursor);
int RunReplay_LogicalTic(void);
unsigned RunReplay_ActorSlot(void *actor,unsigned capacity);
int RunReplay_Simulating(void);
void RunReplay_ResetActorIds(void);
void RunReplay_ForgetActor(void *actor);
int RunReplay_AdvanceMore(int previousLevelTime);
float RunReplay_TimeScale(void);
float RunReplay_Seconds(void);
const char *RunReplay_Status(void);
const char *RunReplay_LastFile(void);
void RunReplay_Shutdown(void);
uint32_t RunReplay_Checksum(void);
/* A native save checkpoint, independent of user save slots. Caller frees it. */
int G_BuildSaveCheckpoint(const char *description,unsigned char **bytes);
extern int p_runaux;
/* Recorded alongside input; old replays have this bit clear. */
#define RUN_AUX_FLASHLIGHT_TOOL 8
/* Older runs only saved the checkpoint cheat flag and used 10-tic shots. */
#define RUN_AUX_SHOTTY_STATE 16
#define RUN_AUX_SHOTTY_ON 32
#define RUN_AUX_SHOTTY_22 (1 << 20)  /* bits 7-19 hold the muzzle mask */
#define RUN_AUX_CYBER_BARREL 64
#define RUN_AUX_MUZZLE_SHIFT 7
#define RUN_AUX_MUZZLE_MASK (0x1fff << RUN_AUX_MUZZLE_SHIFT)
extern void (*R_RunReplayView)(float pitch,int flashlight);
extern int (*R_RunReplayLight)(void);
extern void (*R_FlashlightPutAway)(void);
#ifdef __cplusplus
}
#endif
#endif
