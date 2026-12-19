#ifndef P_DESTRUCTION2_H
#define P_DESTRUCTION2_H
#ifdef __cplusplus
extern "C" {
#endif
extern int p_destruction2;
enum {D2_CONCRETE,D2_METAL,D2_BRICK,D2_STONE,D2_WOOD,D2_DIRT,D2_FLESH,D2_MATERIALS};
int D2_Material(const char *name);
int D2_Surface(float x,float y,float z,float nx,float ny,float nz,int *texture);
float D2_Strength(int material);
const char *D2_InsideTexture(int material);
typedef struct {
    float previous[3],position[3],velocity[3],half[3],angle,previousAngle,spin;
    int material,texture,born,settled;
} d2_fragment_t;
const d2_fragment_t *SV_D2Fragments(int *count);
int SV_D2DoorDamage(int sector,int texture,float area);
void SV_D2DoorBroken(int sector);
int P_D2BreakDoor(int sector);
#ifdef __cplusplus
}
#endif
#endif
