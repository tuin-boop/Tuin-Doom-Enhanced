# Timed Berserk

Enable **F4 > Gameplay > Combat and arenas > Timed Berserk (30 seconds)**.
It starts off. With it enabled, picking up a Berserk pack heals as usual,
selects fists, and grants 30 gameplay seconds of:

- Exactly 500 base damage per successful fist hit.
- 50% faster punch attacks, with matching accelerated Fluid fist animation.
- A small top-edge BERSERK label and thin red bar that drains over the 30 seconds;
  the final five seconds pulse. There is no numeric countdown or damage label.

Another pack refreshes the 30 seconds. When the countdown ends, fists have
their normal speed and damage. Other weapons and chainsaws are unaffected.
The timer follows game time, so pause and bullet time behave like other powerups.
Death hides the timer; starting a new level clears it through Doom's usual power reset.

Turning the option off restores classic lasting Berserk behavior, including
converting an active timed pack into classic strength. The feature is for local
single player and is disabled in classic demos, network games and scored Arcade.
Normal Berserk is unchanged when the option is off.

The remaining duration is stored in the existing strength power field using a
negative count that advances toward zero. Native saves, rewind, and clean-run
checkpoints preserve it without changing the player structure or save layout.
New clean-run recordings retain the option with their gameplay settings; older
recordings default it off when their shorter settings block is read.
