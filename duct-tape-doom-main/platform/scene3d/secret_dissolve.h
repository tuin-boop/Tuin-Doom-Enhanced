#ifndef DOOM_SECRET_DISSOLVE_H
#define DOOM_SECRET_DISSOLVE_H
namespace doom3d {
bool secretDissolveDoor(int sector);
void secretDissolvePrepare();
void secretDissolveTestCamera(Uniforms &camera);
void secretDissolveParticles(const Uniforms &camera);
}
#endif
