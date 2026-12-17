# Tuin Engine - F1 tutorial shortcut hotfix

Download **Tuin-Engine.exe** for the corrected F1 shortcut. This includes all features from the [December 17 release](RELEASE-2026-12-17-BOSS-GUIDE-REWIND.md).

- F1 is now handled before PDA and photo-mode input. It exits those views safely and opens the field guide instead of being swallowed.
- F1 also opens the guide from F4, including a pending binding or colour-wheel view. Held-key repeats and key release do not repeatedly toggle the guide.
- Opening the guide releases held rewind input.
- New tests send marked SDL keyboard events through the real event-routing code, covering gameplay, the main menu, PDA, photo mode, F4, repeats and release. Ordinary desktop input remains excluded from automated tests.
- A separate production-engine check sent Windows F1/F7 key messages with TNT loaded and captured the tutorial opening with startup display disabled.

## Validation

The complete Release build and all **71 registered checks** pass, alongside the four shared geometry contracts. The extended F1 tests also pass with an active key-binding prompt and colour wheel. The production engine was independently checked through Windows key messages. The executable is verified against its embedded native engine hash; SHA-256 checksums accompany the release.
