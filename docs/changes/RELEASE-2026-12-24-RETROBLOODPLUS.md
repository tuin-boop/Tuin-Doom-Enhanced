# Tuin Engine — RetroBloodPlus, barrel explosions and flashlight fog

Download **Tuin-Engine.exe** for Windows and supply your own compatible IWAD. The launcher and engine are bundled together.

## December 24 follow-up (2026.12.24.1)

**F6** now covers both flashlight modes, the smaller dust particles, spark ricochets and the blood and residue defaults. **F7** on the title screen now explains the contributions behind these effects and controller support. This follow-up updates the notes and credits only.

**Tuin / tuin-boop** led feature design and testing with implementation assistance from **OpenAI Codex**. RetroBloodPlus builds on **Brad Harding and the Doom Retro contributors**. The lighting work builds on **Robert Heidenreich and the Duct-Tape DOOM contributors**, with flashlight assets from **Vittorio Romeo and the QuakeVR contributors**.

## RetroBloodPlus

New profiles and the **Standard** preset now use RetroBloodPlus. Existing profiles keep their saved choice. To switch just the blood effect, open **F4 > Advanced options > Combat > Blood style** and choose **RetroBloodPlus** or **Tuin Engine**.

Fresh blood reflects the room. Falling droplets splash on impact and leave irregular wall marks and drips. Shots through bodies and nearby barrel explosions can produce spray even when corpse gibbing is off.

## Barrel explosions

Fast jets of toxic waste are followed by arcing drops that splash again when they hit walls and floors. Wet streaks run down walls and waste follows slopes in damaged floors. Standard and Explosive 2.0 enable residue. Classic leaves it off.

Sparks cool as they fly. Fine sparks can bounce off a wall once and heavier embers twice. Turning off toxic residue keeps the new sparks.

## Flashlight and headlamp

Both lights now reveal drifting dust in a softly lit haze. The fog follows the beam and fades against nearby surfaces. Dust particles are half the size of the first preview. **Atmospheric fog** and **Dust motes** control these effects independently.

## Controller

Press **A / South** to finish the tally, then release and press again to advance.

## Known test issue

A separate solid-world test missed the bullet splash callback on a liquid floor. The cause is still under investigation.

Press F7 on the title screen for credits and licences. SHA256SUMS.txt lists the checksums for the release downloads.
