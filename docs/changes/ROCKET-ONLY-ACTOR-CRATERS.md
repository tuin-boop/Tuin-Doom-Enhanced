# Rocket-only craters on actor hits

Only ordinary rockets project a crater onto nearby solid ground when hitting a player or monster. This applies to cosmetic impact dents and enhanced destruction, including infighting. Imp, Cacodemon, Baron, Mancubus, Revenant and Arachnotron projectiles, plasma and the normal BFG do not receive that actor-hit ground projection. The BFG spray support-cut hook was removed.

Actor contacts remain recorded so an excluded projectile's explosion cannot accidentally carve or mark a surface behind its victim. Direct projectile hits on walls, floors and ceilings retain their existing impact effects. Rocket ground proximity, surface toggles and single-excavation checks remain. The Kamehameha cheat retains its separate explosion-only spherical blast.

Validation: gpu-rocket-actor-ground, gpu-carved-impact-dents, gpu-destruction2, gpu-quake-rocket-impact and gpu-kamehameha passed (25.59 seconds). The actor-impact checks cover rocket support excavation, eight non-rocket types excluded from enhanced excavation, player/infighting cosmetic exclusions, airborne exclusion, surface toggles, native lethal collisions and no duplicate or phantom impact. Bundled launcher checks passed.
