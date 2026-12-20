# Experimental heavy stone secret slabs

**On by default.** Toggle **F4 > Destruction > Destruction and doors > Heavy stone secret slabs (experimental)**, or use the **Heavy stone secret slabs** startup-guide chapter. Enabling asks for confirmation; Enter defaults to cancel. Switching it off immediately restores ordinary door artwork.

The detector accepts supported thin rectangular doors with unkeyed manual activation and ordinary wall artwork on at least one broad face. The inside may use normal DOOR artwork (for example the two E1M2 STARTAN3/DOOR1 secret entrances). A door must itself be an originally marked secret sector, touch one, or reach one through a very small connector with no more than two entrances. Keyed doors, doors with no concealed face, EXIT/switch artwork and remote tagged activators are excluded. This deliberately misses uncertain/custom arrangements rather than changing every door near a secret.

Original secret flags come from the loaded map's sector lump, so discovering a secret does not erase the detector's evidence. Closed walls keep their normal artwork and do not emit hints or particles.

When activated, the concealed wall retracts as a heavy slab. The concealed exterior artwork covers the slab, back, underside and edge faces; no generic stone or interior door artwork is substituted. It shakes for roughly 0.7 seconds with almost no lift, then starts slowly and accelerates up to 1.5 times the ordinary opening speed. Stone grinding and falling dust/grit give it weight. Closed walls keep their original appearance without hints. Closing lowers the slab again; split-sliding mode uses two thick stone halves with the matching centre gap.

The native door height drives the slab's lower edge, keeping the visible opening aligned with the usable gap. Opening timing changes only for recognised secret slabs while this option is enabled. Closing, secret counting and save format remain unchanged; collision tracks the actual mover. The existing stone-movement sound plays at native mover cadence while the slab travels. The wind-up, acceleration, poses and dust are deterministic functions of door height, so rewind reconstructs them without advancing gameplay randomness. Dust is limited to nearby moving slabs. The existing `secret_dissolve` configuration key is retained for compatibility.

Automatic classification can be wrong or miss a secret on unusual maps. Disable the option to restore the normal presentation. It is not applied in multiplayer or vanilla demo recording/playback.

Secret discovery plays Quake's original `misc/secret.wav` from a local Quake install when the local player earns the secret. No Quake audio is bundled; without a local cue, the user's Doom power-up sound is used. See [local sound setup](duct-tape-doom-main/assets/quake-secret/SOURCE.md). It uses the effects volume and works with this slab option enabled or disabled; opening a door alone does not trigger it.
