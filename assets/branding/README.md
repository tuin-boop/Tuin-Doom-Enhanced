# Tuin Engine pixel logo

The transparent PNG is the project logo used by the README, Windows launcher and tilted main-menu signature. It was generated with the built-in image_gen tool, then copied here without resizing or changing its alpha channel.

Design: an industrial TE reactor emblem with a rewind arrow, silver-and-bronze pixel lettering, orange/yellow fire and a cyan reactor stripe. The new pixel version replaces the earlier smooth-metal concept; the smooth concept is not bundled.

Final image-generation prompt:

> Redesign this TUIN ENGINE logo as authentic crisp 1990s PC shooter PIXEL ART. Keep the overall lockup: TE engine-core emblem with rewind arrow on the left, TUIN above smaller ENGINE on the right, and exact readable text TUIN ENGINE. Render EVERYTHING using a clearly visible coarse consistent square-pixel grid, hard stair-step edges, small clusters of pixels, restricted 24-to-32-colour palette and chunky stepped shading. It must look like a lovingly hand-pixeled original game title graphic at roughly 540 by 180 source pixels, then enlarged exactly with nearest-neighbour scaling. Make the pixel grid clearly apparent even in the big letters. No smooth brushed metal, no antialiasing, no fine photographic textures, no vector-smooth edges, no blurry glow, no gradients. Use gunmetal, slate gray and silver with bronze outlines; bright orange/yellow pixel reactor and pixel highlights, one tiny cyan reactor stripe. Use selective pixel dithering and bold black shadow clusters to give shallow forged depth. Preserve strong readability and a distinctive compact monogram. True transparent background outside the logo. Not a screenshot or mockup; one finished pixel-art logo on transparent background. Exact text TUIN ENGINE, no extra text.

## Application icon

`tuin-engine-icon.png` is the user-supplied transparent 63x63 TE emblem. It is separate from the full Tuin Engine wordmark above. `tuin-engine.ico` contains 16, 24, 32, 48, 64, 128 and 256 pixel frames, preserving transparency and crisp pixel scaling. Rebuild the ICO and the native PNG header with `powershell -NoProfile -ExecutionPolicy Bypass -File launcher/make-icon.ps1`.

The Windows launcher embeds the ICO as its executable resource and uses it for the launcher and LAN window icons. The native engine has the same Windows executable resource and uses the embedded PNG for its SDL game-window icon. The artwork is bundled in the executables; external image files are not needed at runtime.
