# Netmode backpacks

`netmode on` enables local respawns without reloading the level. On death, the player drops a backpack at their position. After using Use to respawn, touch the backpack to recover weapons, remaining ammunition, the backpack capacity upgrade and any armour surviving the fatal hit. Keys already stay on the player; health and temporary powers are not recovered.

Ammo is added up to the current capacity. Excess remains in the drop for another visit. Collecting weapons gives no bonus ammo, and a drop never grants the capacity upgrade unless the dead player had it. Drops do not count toward map item totals. Existing drops remain collectible if netmode is turned off. Normal Doom backpack pickups retain their usual behaviour.

The LibreQuake backpack model and its embedded skin, plus the LibreQuake palette, are built into the executable. World lighting, flashlight and depth occlusion apply. The model stays available with VoxelDoom turned off; software rendering uses the ordinary Doom backpack sprite. No Quake or LibreQuake installation is needed. The supplied LibreQuake licence and contributor credits are retained with the assets.

Drops and netmode status are stored in an optional save trailer; older native saves still load. Inventory participates in rewind. Each level keeps at most 128 abandoned drops, replacing the oldest slot when full. Drops clear on a new level. Multiplayer, recorded demos and scored Arcade runs do not create these drops.

Validation: actual death and respawn, exact weapon/ammo recovery, capacity restoration, partial pickups, native disk save/load, embedded mesh decode, and the normal netmode-off restart path.
