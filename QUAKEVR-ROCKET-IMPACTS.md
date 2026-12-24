# QuakeVR rocket explosions

Change **F4 > Advanced options > Environment > Blasts and rubble > QuakeVR rocket explosions**.
New profiles, Standard and Explosive 2.0 enable this effect. Classic turns it off. Existing profiles keep their saved setting until you change it or apply a preset.

Player rocket impacts use the original QuakeVR explosion, smoke, spark,
rock and fire textures, plus its 80-triangle molten debris model and six
skins. The burst emits 256 ramping embers, 64 sparks, 48 small rock sprites,
six growing fireballs, three rising smoke clouds and up to twelve tumbling
molten chunks. Moving chunks leave flame and smoke, with up to eight nearby
orange lights. Doom's original impact animation, including a loaded voxel
replacement, is hidden while this option is enabled. The Fluid impact particle
burst is replaced; the existing rocket flight plume remains.
Indoor smoke buildup defaults to on and also receives these rocket impacts,
so repeated indoor explosions leave a haze after the immediate smoke clears.
The haze uses the original QuakeVR smoke texture. Smoke is composited against
completed scene depth, fading across a 24-unit intersection band at walls,
floors, ceilings and actors, and fading near the camera. This avoids a hard
billboard cut line. The pass supports both single-sample rendering and MSAA.
Shotguns and other guns add smaller muzzle clouds to the same indoor haze,
with less smoke per rapid-fire shot. Rockets remain the heaviest source.
Gun haze is 30% denser than its initial setting. Exploding barrels emit the
same indoor haze as rocket impacts, with the same lifetime and particle cap.
This setting works with both classic and Fluid weapon models.
Pistol and chaingun haze lasts 25 seconds; shotgun haze lasts 30 seconds after
the last nearby shot. Individual shots retain their light opacity, while
repeated fire adds density up to 45% per cloud. After firing stops, it fades
out gradually. Blast merges preserve a longer-lived gun cloud.

This is a native adaptation of QuakeVR's explosion preset and debris, using
Tuin's collision and rendering. It does not import Quake's physics engine,
VR runtime or gameplay. Damage and ammo use are unchanged; Doom's rocket
explosion audio remains. Underwater impacts retain Tuin's liquid reactions.
Particles advance on simulation ticks, including bullet time, and their
state is captured by rewind. Pools are limited to 1536 particles and 96
molten chunks; toggling off or loading a level clears the effect.

See the asset README for provenance and regeneration instructions.

When enabled, the QuakeVR blast replaces the original player-rocket explosion sprite or voxel. Flying rockets, damage and other projectiles keep their normal behavior. Switching the option off restores the original blast.
