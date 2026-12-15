#ifndef DOOM_P_REWIND_H
#define DOOM_P_REWIND_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
extern int p_rewind;
void P_RewindKey(int down);
int P_RewindTicker(void);
void P_RewindCapture(void);
void P_RewindClear(void);
int P_RewindActive(void);
float P_RewindSeconds(void);
size_t P_RewindMemory(void);
/* Shared immutable visual chunks count once across all retained frames. */
void P_RewindSharedBytes(size_t bytes,int retain);
int P_RewindGameTic(void);
void P_RewindSetGameTic(int tic);
/* Only used by module state collectors during capture/restore. */
int P_RewindRestoring(void);
void P_RewindBytes(void *data,size_t size);
void P_RewindAttach(void *object,size_t bytes,void (*restore)(void*),void (*destroy)(void*));
#define REWIND_STATE(value) P_RewindBytes(&(value),sizeof(value))
extern void (*R_RewindState)(void);
extern void (*R_RewindRestored)(void);
extern void (*R_RewindSilence)(void);
extern int (*R_RewindReady)(void);
#ifdef __cplusplus
}
#endif
#endif
