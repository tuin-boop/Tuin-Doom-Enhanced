# Toxic barrel residue

Exploding barrels scatter procedural green splatters, small droplets and wall streaks. A wet surface shader adds slow normal ripples, light reflections and grazing highlights. It is cosmetic: no damage, collision or ammunition changes.

Enabled in Standard and Explosive 2.0; Classic disables it. Change **F4 > Advanced options > Environment > Blasts and rubble > Toxic barrel residue**. It works independently of blood settings and uses its own cosmetic random state.

Deposits are clipped to receiver surfaces; floor marks continue over adjacent open sectors at the same height. Removed terrain is excluded to avoid suspended paint cards. Liquid floors do not receive a second flat puddle. Wall marks follow their original moving surface anchors. Each burst throws 48 airborne drops. Wall rivulets advance at different speeds. On damaged floors the effect samples the local downhill path and draws a narrow stream, stopping at gaps, cliffs and sector boundaries.

Nearby flat puddles request the scene mirror even when general liquid reflections are disabled. The renderer shares one plane, giving reflective water priority. Other heights and walls use wet glints. A burst sends out tapered sparks, fast jets and slower arcing drops. Flying drops pass through open doorways and splash on contact with solid walls or floors. Secondary beads are cosmetic and cannot trigger further splashes. The engine allows up to 240 flying drops and 128 secondary bursts at once.

The shared cap is 256 receiver patches. Marks stay wet for 15 seconds and dry gradually over the next 45 seconds. The dark green stains stay matte until newer deposits replace them or the level changes or reloads. Rewind restores the deposit list and cosmetic random state. Residue is not stored in disk saves, matching the existing transient impact effects.
