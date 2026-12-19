# John Romero's boomstick

Type **johnromeroboomstick** during live single-player gameplay. It gives and equips the super shotgun, with at least 20 shells (up to your ammo limit). It does not give armor, keys or other weapons. Afterward, use the shotgun key or weapon wheel to select it again. The cheat works with classic and Fluid weapon animations; ownership and ammo survive saves.

Doom 1 needs the original super shotgun assets. The launcher imports its eleven sprite lumps and four sounds from a Doom II IWAD in its game list or beside the selected Doom IWAD. Imported resources are cached privately under `%LOCALAPPDATA%/DERPSolidMapsLauncher/super-shotgun`. No Doom II maps, textures or palette are imported. Once cached, the original source does not need to remain alongside Doom 1.

If the resources are missing, the cheat displays a message rather than granting an unusable weapon. Add your own DOOM2.WAD to the launcher and launch Doom 1 again. Commercial IWAD assets are not embedded in the distributed EXE. Doom II launches retain their normal built-in super shotgun.

The cheat is disabled during network games, demo recording/playback and scored Arcade runs. There is no F5 menu entry.

Validation: private Doom 1 sessions exercise the actual SDL keyboard route, including the C key consumed by right lean, blocked contexts, preserved original sprites/maps, equip, firing/reload, two-shell use, weapon selection and actual save/load. Both classic and Fluid animation paths are exercised, plus a missing-resource case. Launcher checks verify resource-only import and unchanged Doom II launch selection.
