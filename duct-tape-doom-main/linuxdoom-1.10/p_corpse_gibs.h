#ifndef P_CORPSE_GIBS_H
#define P_CORPSE_GIBS_H
#ifdef __cplusplus
extern "C" {
#endif
struct mobj_s;
/* Legacy replay/config field: bit 0 barrels, bit 1 rockets. */
extern int p_barrelcorpsegibs;
extern void (*R_BodySplash)(struct mobj_s *,struct mobj_s *,int);
extern void (*R_BloodGib)(struct mobj_s *);
extern void (*R_CorpseGib)(struct mobj_s *,struct mobj_s *,int);
int P_ExplosionCorpseGibsEnabled(void);
int P_CorpseGibBlast(const struct mobj_s *explosion);
int P_ExplosionCorpseCandidate(const struct mobj_s *target);
void P_ExplosionGibCorpse(struct mobj_s *target,struct mobj_s *explosion,int damage);
#ifdef __cplusplus
}
#endif
#endif
