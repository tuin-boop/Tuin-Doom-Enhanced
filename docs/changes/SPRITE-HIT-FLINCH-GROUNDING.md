# Sprite feet during hit flinches

Living monster sprites already fit their patch bounds above the rendered floor. The hit-flinch strip renderer previously used the unadjusted actor origin instead of that fitted position. Original Doom patch offsets can extend several rows below the actor origin, so a hit briefly put the feet below a dry floor before returning to the normal sprite.

The flinch path now uses the same fitted sprite origin as the ordinary quad. Fluid walking, collision, actor positions, voxel pivots, intentional liquid foot clipping and corpse/fall placement are unchanged.

`gpu-sprite-flinch-grounding` creates real hit-flinch impulses for a zombieman, shotgun guy, imp, demon and Baron. It checks generated sprite geometry from eight viewing directions at three interpolation fractions: 120 cases remain above the dry floor.
