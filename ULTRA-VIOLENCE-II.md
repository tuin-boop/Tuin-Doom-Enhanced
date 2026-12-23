# Ultra-Violence II

Choose **Ultra-Violence II** between Ultra-Violence and Nightmare in New Game, or use `-skill 6`. It is also available in the in-game LAN lobby and launcher LAN difficulty list.

The mode is Ultra-Violence with Doom’s standard fast-monster rules: aggressive attack cadence, faster Demon/Spectre animation and movement cadence, and faster Imp/Cacodemon/Baron projectiles. Monster/item placement, health, damage and pickup ammunition match Ultra-Violence. Nightmare respawning, doubled ammo and zero initial reaction time are not enabled.

The original skill IDs 0–4 are preserved; the new skill is appended as ID 5. Nightmare remains menu-selectable with its existing warning and rules. Saved games retain the new difficulty. Repeated map starts or save loads apply fast timing once, and switching to a normal difficulty restores the original state timings/projectile speeds. Explicit `-fast` and `-respawn` launch flags retain their respective meanings.

Validation covers the actual menu selection, matching Ultra-Violence actor populations and item totals, normal pickup ammo and player damage, fast-state/projectile cadence, repeated transitions, native save/load, Nightmare rules and repeated `-fast` initialization.
