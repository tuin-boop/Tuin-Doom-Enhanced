# Building on Windows

Install Visual Studio 2022 C++ Build Tools with CMake support and the Windows SDK. The launcher uses the .NET Framework C# compiler included with Windows.

From the repository root, run:

```powershell
powershell -ExecutionPolicy Bypass -File launcher/build.ps1
```

Application icon and credits sources are checked in, so normal builds do not need to regenerate them. After editing the icon source, run `powershell -NoProfile -ExecutionPolicy Bypass -File launcher/make-icon.ps1`. After editing credit/licence materials, run `python duct-tape-doom-main/tools/embed-credits.py` to refresh the native viewer and exact-byte notice archive before rebuilding.

The resulting single executable is `single-exe/Tuin-Engine.exe`. The script embeds the engine, launcher image, Tuin Engine pixel logo, graphics defaults, crater material and the three mod archives. Vendored dependency sources are in `dependencies/`. No commercial IWAD is supplied.

To enable gameplay/GPU checks, configure with your own IWAD:

```powershell
cmake -S duct-tape-doom-main -B build -G "Visual Studio 17 2022" -A x64 -DDOOM_BUILD_SDL=ON -DDOOM_RENDER3D=ON -DBUILD_TESTING=ON -DDOOM_TEST_GPU=ON -DDOOM_GAME_DATA="C:/Games/Doom/DOOM.WAD"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

GPU tests create game windows. The original engine documentation is preserved in `duct-tape-doom-main/README.md`; the root README describes this customized build. The weapon-switch capture data and its regeneration procedure are documented in `duct-tape-doom-main/tools/switch-reference/README.txt`.

Shared destruction geometry tests: `cmake -S . -B volume-build`, `cmake --build volume-build --config Release`, then `ctest --test-dir volume-build -C Release --output-on-failure`.
