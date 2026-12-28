# In-game console

Press **~** (the grave/backtick key, usually below Escape) to open or close the console. Enter runs a command. **Tab** shows every command and alias. Up/Down browses recent commands; PgUp/PgDn or the mouse wheel scrolls output. Escape closes it. Single-player gameplay pauses while it is open and resumes at its previous pause state.

Commands are case-insensitive:

| Command | Effect |
|---|---|
| `god` / `iddqd` | Toggle god mode |
| `giveall` / `idkfa` | Give weapons, ammo, armor and keys |
| `idfa` | Give weapons, ammo and armor |
| `noclip` / `idclip` | Toggle walking through walls |
| `notarget` | Toggle monsters ignoring the player |
| `fly` / `idfly` | Toggle flight |
| `tuinshotty` | Toggle rapid fire without pumping the regular shotgun. Held fire uses one shell every 15 game ticks. Clean runs record the toggle. |
| `johnromeroboomstick` | Give and equip the super shotgun, with at least 20 shells |
| `johnromerogod` | Toggle Romero rockets |
| `help` / `commands` | Show every command |
| `clear` | Clear console output |
| `close` | Close the console |

Cheat commands require a live player in a single-player game and are blocked in multiplayer, vanilla demos and scored Arcade runs. The console uses the existing cheat effects. For Doom 1 SSG resources, see [Doom 1 boomstick](DOOM1-BOOMSTICK.md).

Consumed lean/rewind keys now reach the queued cheat parser without triggering ordinary gameplay bindings. This lets `johnromeroboomstick` work when C is bound to right lean. Default lean controls are **X left / C right**; Z remains rewind. Old Z lean bindings migrate to a non-conflicting key when settings load.
