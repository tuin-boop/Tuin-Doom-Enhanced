# DOOM Retro HUD

`STBAR.png` is the original 576x32 widescreen status-bar artwork from
`res/STBAR.png` in the user's doomretro-master (2).zip. Copyright Brad Harding
and DOOM Retro contributors; GPL-3.0-or-later. See
`licenses/DOOM-RETRO-GPL-3.0.md` at the repository root.

Tuin's native adapter follows the small HUD in `src/hu_stuff.c` and the
widescreen background/widgets in `src/st_stuff.c`. Numbers, live faces,
armor, ammunition and key artwork come from the user's loaded IWAD.
Source: https://github.com/bradharding/doomretro

Regenerate the embedded original with
`python duct-tape-doom-main/tools/embed-retro-hud.py` from the repository root.
