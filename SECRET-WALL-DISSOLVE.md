# Experimental secret-wall dissolve

**Off by default.** Enable **F4 > Destruction > Destruction and doors > Dissolving secret walls (experimental)**, or use the **Secret wall dissolve** startup-guide chapter. Enabling asks for confirmation; Enter defaults to cancel. Switching it off immediately restores ordinary door artwork.

The detector accepts supported thin rectangular doors with unkeyed manual activation and ordinary wall artwork on at least one broad face. The inside may use normal DOOR artwork (for example the two E1M2 STARTAN3/DOOR1 secret entrances). A door must itself be an originally marked secret sector, touch one, or reach one through a very small connector with no more than two entrances. Keyed doors, doors with no concealed face, EXIT/switch artwork and remote tagged activators are excluded. This deliberately misses uncertain/custom arrangements rather than changing every door near a secret.

Original secret flags come from the loaded map's sector lump, so discovering a secret does not erase the detector's evidence. Closed walls keep their normal artwork and do not emit hints or particles.

When activated, the full stationary wall fractures into small textured pieces, starting around the centre with irregular scattered timing. Pieces rotate in three dimensions, push outward, scatter and shrink away, with blue-white sparks between them. The same effect replaces vertical and split door panels. Closing doors re-form in reverse.

The original ceiling/door progress still drives movement and the collision gap; this is a renderer experiment, with no new gameplay thinkers, damage rules or save format. Fragment positions are calculated from door progress, so rewind reconstructs them without advancing the gameplay random generator. Effects are limited to nearby moving doors and a maximum of 384 sparks per frame. Small flying chips are decorative debris.

Automatic classification can be wrong or miss a secret on unusual maps. Disable the option to restore the normal presentation. It is not applied in multiplayer or vanilla demo recording/playback.
