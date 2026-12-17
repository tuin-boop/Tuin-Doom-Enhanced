#ifndef P_SIDE_DOORS_H
#define P_SIDE_DOORS_H
#ifdef __cplusplus
extern "C" {
#endif
extern int p_sidewaysdoors;
typedef struct {
 int sector,face[2],side[2];
 float x,y,ux,uy,halfWidth,halfDepth,top,openHeight;
} side_door_t;
int SD_Enabled(void);
const side_door_t *SD_Description(int sector);
float SD_RenderCeiling(int sector,float ordinary);
#ifdef __cplusplus
}
#endif
#endif
