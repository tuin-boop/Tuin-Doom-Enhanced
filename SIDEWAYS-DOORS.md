# Experimental split sliding doors

Enable **F4 > Destruction > Destruction and doors > Split sliding doors (experimental)**. Default: off. Toggle off to return to the ordinary vertical door animation.

Supported thin rectangular manual, key and tagged doors split at the centre, with two textured panels sliding into the sides. The upper textured header moves with the panels too. The door tunnel reaches the taller adjoining ceiling, and the lower room retains its real ceiling step. The opening is full height; its changing width controls native actor movement, hitscan, projectile collision and sight through the shared solid field. A blocked closing door uses the existing Doom reversal behaviour.

The original door thinker still supplies triggers, keys, speed, waiting and reversal. The existing ceiling driver is also the saved/rewound state, so no additional native thinker or save layout is introduced. Clean-run recordings include the setting; older clean runs default it off.

This first trial is limited to local accelerated play through the launcher (solid maps). A supported sector must be rectangular, 32–512 units wide, 1–64 units deep, at least 1.5 times wider than deep, with two full-width textured entrance faces and a 48–256 unit opening. Other sectors keep their vertical animation. Demo/network/arcade modes retain ordinary doors.

Sliding panels cannot be excavated in this trial. Existing destruction remains elsewhere. The room-light baking and door-track effects still use the original map/door systems; this is an experimental gameplay and rendering option rather than a new map format.

Validation includes source/tile agreement, closed/partial/open gaps, centred and edge actor fits and rays, closing cache invalidation, toggling, field rewind and native E1M1 trigger/movement/shot/blocked-close checks, including the secret and exit-approach doors below height zero. Edge geometry is checked from the real floor to the full panel top.
