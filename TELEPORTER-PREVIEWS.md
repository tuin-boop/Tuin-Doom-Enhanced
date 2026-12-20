# Teleporter destination previews

A shimmering oval above a nearby player teleporter shows the world from its destination. Its green rim uses square animated cells and distinct opacity bands, with 28 small green pixel particles drifting around it. The destination picture retains its original resolution and filtering. It uses the same destination lookup as teleport movement, the exit marker's facing direction, the destination floor height and the player's eye height. Looking up or down carries through to the view, as it does when teleporting.

Toggle **F4 > Textures > Surface detail > Teleporter destination previews**, or adjust the setting from the startup guide's Teleporter previews chapter. The entire effect, including its animated rim, is capped at 80 map units above the pad floor and fits below the ceiling. It starts enabled and is visual only: crossing the original trigger still performs the normal teleport.

Only one entrance is active at a time: the nearest visible candidate within **320 map units**. Walls and closed doors hide previews. The destination renders into one **320 x 400** texture at most **15 times per second**, with an immediate refresh when switching entrances, returning from outside range or rewinding. The rim glints in ten animation steps per second. There are no recursive portal/reflection passes. Distant entrances do no capture work.

The preview supports classic Doom player teleport triggers (39 and 97). Monster-only and already-used one-shot triggers are excluded. Several exits with the same tag follow the exact sector/thinker selection order used by the game. Map changes, save loads and rewinds resolve actors again rather than retaining destination actor pointers.

The destination includes map geometry, sky, actors and supported voxels. Its reduced-cost capture omits extra reflection passes, the player's weapon/HUD and foreground screen effects. A preview is an arrival camera, rather than a traversable portal or a promise that an occupied destination will accept the teleport.
