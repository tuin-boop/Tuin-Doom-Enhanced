cmake_minimum_required(VERSION 3.21)
project(DOOM VERSION 1.10 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(DOOM_BUILD_X11 "Build the historical Linux X11/OSS executable" OFF)
option(DOOM_BUILD_SDL "Build the native playable SDL3 app" OFF)
option(DOOM_RENDER3D "Build the accelerated 3D renderer (SDL_gpu: Metal or Vulkan)" ON)
option(DOOM_TEST_GPU "Test 3D renderer gameplay (requires a desktop with Metal or Vulkan)" OFF)
set(DOOM_GAME_DATA "" CACHE FILEPATH "Optional IWAD to bundle as the default game")
option(DOOM_SOUNDFONT "Bundle the GeneralUser GS SoundFont (32 MB download) for SoundFont music" ON)
set(DOOM_RELEASE_VERSION "0.1.0" CACHE STRING "Release version shown in the Mac app")
option(DOOM_ENABLE_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)
include(CTest)
include(TestBigEndian)
test_big_endian(DOOM_BIG_ENDIAN)

add_library(doom_options INTERFACE)
target_compile_definitions(doom_options INTERFACE NORMALUNIX DOOM_PORTABLE)
if(DOOM_BIG_ENDIAN)
    target_compile_definitions(doom_options INTERFACE DOOM_BIG_ENDIAN)
endif()
if(WIN32)
    target_compile_definitions(doom_options INTERFACE _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
else()
    target_compile_definitions(doom_options INTERFACE _POSIX_C_SOURCE=200809L)
endif()
if(MSVC)
    target_compile_options(doom_options INTERFACE /W3)
else()
    target_compile_options(doom_options INTERFACE
        -Wall -Werror=implicit-function-declaration -Werror=incompatible-pointer-types
        -Werror=int-to-pointer-cast -Werror=pointer-to-int-cast)
endif()
if(DOOM_ENABLE_SANITIZERS)
    if(MSVC)
        message(FATAL_ERROR "Sanitizer preset requires GCC or Clang")
    endif()
    target_compile_options(doom_options INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(doom_options INTERFACE -fsanitize=address,undefined)
endif()

set(DOOM_SOURCES
    linuxdoom-1.10/am_map.c
    linuxdoom-1.10/d_deh.c
    linuxdoom-1.10/d_items.c
    linuxdoom-1.10/d_main.c
    linuxdoom-1.10/d_net.c
    linuxdoom-1.10/doomdef.c
    linuxdoom-1.10/doomstat.c
    linuxdoom-1.10/dstrings.c
    linuxdoom-1.10/f_finale.c
    linuxdoom-1.10/f_wipe.c
    linuxdoom-1.10/g_game.c
    linuxdoom-1.10/g_mapinfo.c
    linuxdoom-1.10/hu_lib.c
    linuxdoom-1.10/hu_stuff.c
    linuxdoom-1.10/info.c
    linuxdoom-1.10/m_argv.c
    linuxdoom-1.10/m_bbox.c
    linuxdoom-1.10/m_cheat.c
    linuxdoom-1.10/m_menu.c
    linuxdoom-1.10/m_misc.c
    linuxdoom-1.10/m_random.c
    linuxdoom-1.10/p_ceilng.c
    linuxdoom-1.10/p_arena.c
    linuxdoom-1.10/p_doors.c
    linuxdoom-1.10/p_enemy.c
    linuxdoom-1.10/p_floor.c
    linuxdoom-1.10/p_fluid.c
    linuxdoom-1.10/p_notices.c
    linuxdoom-1.10/p_deathpack.c
    linuxdoom-1.10/p_inter.c
    linuxdoom-1.10/p_bosshealth.c
    linuxdoom-1.10/p_lights.c
    linuxdoom-1.10/p_map.c
    linuxdoom-1.10/p_maputl.c
    linuxdoom-1.10/p_mobj.c
    linuxdoom-1.10/p_dig.c
    linuxdoom-1.10/p_digwall.c
    linuxdoom-1.10/p_plats.c
    linuxdoom-1.10/p_pspr.c
    linuxdoom-1.10/p_saveg.c
    linuxdoom-1.10/p_setup.c
    linuxdoom-1.10/p_sight.c
    linuxdoom-1.10/p_spec.c
    linuxdoom-1.10/p_switch.c
    linuxdoom-1.10/p_telept.c
    linuxdoom-1.10/p_tick.c
    linuxdoom-1.10/p_user.c
    linuxdoom-1.10/p_tiny.c
    linuxdoom-1.10/r_bsp.c
    linuxdoom-1.10/r_data.c
    linuxdoom-1.10/r_draw.c
    linuxdoom-1.10/r_main.c
    linuxdoom-1.10/r_plane.c
    linuxdoom-1.10/r_segs.c
    linuxdoom-1.10/r_sky.c
    linuxdoom-1.10/r_things.c
    linuxdoom-1.10/s_sound.c
    linuxdoom-1.10/sounds.c
    linuxdoom-1.10/st_lib.c
    linuxdoom-1.10/st_stuff.c
    linuxdoom-1.10/tables.c
    linuxdoom-1.10/v_video.c
    linuxdoom-1.10/wi_stuff.c
)
# The engine parts every game program shares: WAD access, the zone, byte
# order and fixed point.
add_library(doom_engine STATIC linuxdoom-1.10/m_fixed.c linuxdoom-1.10/m_swap.c
    linuxdoom-1.10/w_wad.c linuxdoom-1.10/z_zone.c)
target_include_directories(doom_engine PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/linuxdoom-1.10")
target_link_libraries(doom_engine PUBLIC doom_options)
find_package(Threads REQUIRED)
add_library(doom_core STATIC ${DOOM_SOURCES} platform/run_replay.cpp platform/rewind.cpp platform/rewind_priority.cpp platform/solid_runtime.cpp platform/side_doors.cpp platform/destruction2.cpp ../volume.cpp ../scene.cpp ../map_source.cpp ../map_world.cpp)
set_target_properties(doom_core PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
add_library(doom_zip STATIC third_party/miniz/miniz.c third_party/miniz/miniz_zip.c
    third_party/miniz/miniz_tinfl.c third_party/miniz/miniz_tdef.c)
target_include_directories(doom_zip PUBLIC third_party/miniz)
add_library(doom_mod_archive STATIC platform/mod_archive.cpp platform/mod_sounddefs.cpp
    platform/mod_audio.cpp platform/mod_soundbank.cpp platform/mod_textures.cpp platform/fluid_weapons.cpp third_party/stb/stb_vorbis.c)
target_compile_features(doom_mod_archive PUBLIC cxx_std_17)
target_compile_definitions(doom_mod_archive PRIVATE STB_VORBIS_NO_STDIO)
target_link_libraries(doom_mod_archive PUBLIC doom_zip)
target_sources(doom_core PRIVATE linuxdoom-1.10/w_pk3.c)
target_link_libraries(doom_core PUBLIC doom_zip)
target_include_directories(doom_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/linuxdoom-1.10")
target_link_libraries(doom_core PUBLIC doom_options doom_engine Threads::Threads)
if(NOT WIN32)
    target_link_libraries(doom_core PUBLIC m)
endif()

# A game program's parts: its simulation and its answers to
# platform/game_profile.h. The shared platform sources (renderer, audio, F4
# panel) are compiled into each game program against that game's headers.
add_library(doom_game INTERFACE)
target_sources(doom_game INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/platform/games/doom/profile.c" "${CMAKE_CURRENT_SOURCE_DIR}/platform/games/doom/map_fixes.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/platform/games/doom/materials.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/platform/games/doom/authored.c")
target_link_libraries(doom_game INTERFACE doom_core)

# Heretic: Raven's game code (heretic/), with heretic/derp/ answering the
# DOOM headers the shared platform code includes.
set(HERETIC_SOURCES
    heretic/am_map.c heretic/ct_chat.c heretic/d_main.c heretic/d_net.c heretic/f_finale.c
    heretic/g_game.c heretic/in_lude.c heretic/info.c heretic/m_misc.c heretic/mn_menu.c
    heretic/p_ceilng.c heretic/p_doors.c heretic/p_enemy.c heretic/p_floor.c heretic/p_inter.c
    heretic/p_lights.c heretic/p_map.c heretic/p_maputl.c heretic/p_mobj.c heretic/p_plats.c
    heretic/p_pspr.c heretic/p_setup.c heretic/p_sight.c heretic/p_spec.c heretic/p_switch.c
    heretic/p_telept.c heretic/p_tick.c heretic/p_user.c heretic/r_bsp.c heretic/r_data.c
    heretic/r_draw.c heretic/r_main.c heretic/r_plane.c heretic/r_segs.c heretic/r_things.c
    heretic/s_sound.c heretic/sb_bar.c heretic/sounds.c heretic/tables.c heretic/v_video.c
)
add_library(heretic_core STATIC EXCLUDE_FROM_ALL ${HERETIC_SOURCES})
target_include_directories(heretic_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/heretic"
    "${CMAKE_CURRENT_SOURCE_DIR}/heretic/derp")
target_link_libraries(heretic_core PUBLIC doom_options doom_engine)
if(NOT MSVC)
    # Raven's code as released: K&R-style declarations and DOS-era casts.
    # Watcom's char was signed (-j); ticcmds and tables rely on it. Source
    # options come after doom_options' -Wall, so the quieting sticks.
    target_compile_options(heretic_core PRIVATE -fsigned-char)
    set_source_files_properties(${HERETIC_SOURCES} PROPERTIES COMPILE_OPTIONS
        "-Wno-unused;-Wno-unused-but-set-variable;-Wno-parentheses;-Wno-dangling-else;-Wno-missing-braces;-Wno-char-subscripts;-Wno-switch;-Wno-deprecated-non-prototype;-Wno-unsequenced;-Wno-misleading-indentation;-Wno-sometimes-uninitialized;-Wno-logical-not-parentheses;-Wno-sizeof-pointer-memaccess;-Wno-pointer-sign;-Wno-absolute-value;-Wno-shift-negative-value;-Wno-format;-Wno-non-literal-null-conversion;-Wno-unknown-warning-option")
endif()
if(NOT WIN32)
    target_link_libraries(heretic_core PUBLIC m)
endif()
add_library(heretic_game INTERFACE)
target_sources(heretic_game INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/platform/games/heretic/profile.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/platform/games/heretic/materials.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/heretic/i_derp.c")
target_link_libraries(heretic_game INTERFACE heretic_core)

# A complete link of the engine without graphics/audio dependencies.
add_library(doom_headless_platform OBJECT platform/i_headless.c platform/i_portable_system.c)
target_link_libraries(doom_headless_platform PUBLIC doom_core)
add_executable(doom-headless platform/headless_main.c)
target_link_libraries(doom-headless PRIVATE doom_headless_platform)

if(DOOM_BUILD_SDL)
    # enable_language() must run at directory scope, not inside the functions
    # below, and before SDL is added as a subproject.
    if(DOOM_RENDER3D)
        # Embed the project logo without committing a duplicate generated byte array.
        set(TUIN_LOGO_FILE "${CMAKE_CURRENT_SOURCE_DIR}/../assets/branding/tuin-engine-logo.png")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${TUIN_LOGO_FILE}")
        file(READ "${TUIN_LOGO_FILE}" TUIN_LOGO_HEX HEX)
        string(REGEX REPLACE "(..)" "0x\\1," TUIN_LOGO_BYTES "${TUIN_LOGO_HEX}")
        file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/tuin_engine_logo.h"
            CONTENT "static const unsigned char tuin_engine_logo_png[]={@TUIN_LOGO_BYTES@};\n" @ONLY)
        set_source_files_properties(platform/scene3d/scene.cpp PROPERTIES
            INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}/generated")
        enable_language(CXX)
    endif()
    if(APPLE)
        enable_language(OBJCXX)
    endif()
    find_package(SDL3 3.2 CONFIG QUIET)
    if(NOT SDL3_FOUND)
        include(FetchContent)
        set(SDL_SHARED OFF CACHE BOOL "" FORCE)
        set(SDL_STATIC ON CACHE BOOL "" FORCE)
        set(SDL_TESTS OFF CACHE BOOL "" FORCE)
        set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(SDL3
            URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-3.4.18.tar.gz
            URL_HASH SHA256=9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3)
        FetchContent_MakeAvailable(SDL3)
    endif()
    # Nuked OPL3 (LGPL-2.1+) emulates the FM chip for OPL music.
    include(FetchContent)
    FetchContent_Declare(NukedOPL3
        URL https://github.com/nukeykt/Nuked-OPL3/archive/765ec962e473aeb767e4cba74ffdc8f588ffbfe8.tar.gz
        URL_HASH SHA256=2fad908c3904d3ef51b55e0d6a8980c7142942e2d0baa7e99bf038cf0a41199d)
    FetchContent_MakeAvailable(NukedOPL3)
    add_library(nuked_opl3 STATIC "${nukedopl3_SOURCE_DIR}/opl3.c")
    target_include_directories(nuked_opl3 PUBLIC "${nukedopl3_SOURCE_DIR}")
    # TinySoundFont (MIT) plays General MIDI scores from a SoundFont bank.
    FetchContent_Declare(TinySoundFont
        URL https://github.com/schellingb/TinySoundFont/archive/853a0a171759f1ddba0de1442133a75912bbeffa.tar.gz
        URL_HASH SHA256=76c356df524f71f2a34f67fa0cb2cb946036fe7a65d2930a849569c5e742fa57)
    FetchContent_MakeAvailable(TinySoundFont)
    # Music: the score loaders and player, the OPL synth (built from the chip
    # manual and the lump formats, see platform/audio/opl_music_spec.md) and
    # the SoundFont synth. platform/i_music.c and platform/audio/mixer_music.c
    # are the game's side.
    add_library(doom_music STATIC platform/audio/music_score.c platform/audio/music_player.c
        platform/audio/opl_chip.c platform/audio/opl_genmidi.c platform/audio/opl_voices.c
        platform/audio/sf2_synth.c)
    target_include_directories(doom_music PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/platform/audio")
    target_include_directories(doom_music PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/linuxdoom-1.10")
    target_include_directories(doom_music PRIVATE "${tinysoundfont_SOURCE_DIR}")
    target_link_libraries(doom_music PUBLIC nuked_opl3 doom_options)
    if(NOT WIN32)
        target_link_libraries(doom_music PUBLIC m)
    endif()
    # GeneralUser GS v2.0.3 (S. Christian Collins; its own license allows
    # bundling) is the default SoundFont bank, beside the game in soundfonts/.
    if(DOOM_SOUNDFONT)
        set(DOOM_SOUNDFONT_COMMIT 97049183643d5fc5a9322a69c5b09efb667c6c3a)
        set(DOOM_SOUNDFONT_DIR "${CMAKE_CURRENT_BINARY_DIR}/soundfonts")
        # A source release carries the bank, so it builds offline.
        set(DOOM_SOUNDFONT_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/dependencies/soundfonts")
        if(NOT EXISTS "${DOOM_SOUNDFONT_DIR}/GeneralUser-GS.sf2" AND EXISTS "${DOOM_SOUNDFONT_SOURCE}/GeneralUser-GS.sf2")
            file(COPY "${DOOM_SOUNDFONT_SOURCE}/GeneralUser-GS.sf2" "${DOOM_SOUNDFONT_SOURCE}/GeneralUser-GS-LICENSE.txt"
                DESTINATION "${DOOM_SOUNDFONT_DIR}")
        endif()
        if(NOT EXISTS "${DOOM_SOUNDFONT_DIR}/GeneralUser-GS.sf2")
            file(DOWNLOAD
                "https://raw.githubusercontent.com/mrbumpy409/GeneralUser-GS/${DOOM_SOUNDFONT_COMMIT}/GeneralUser-GS.sf2"
                "${DOOM_SOUNDFONT_DIR}/GeneralUser-GS.sf2"
                EXPECTED_HASH SHA256=9575028c7a1f589f5770fccc8cff2734566af40cd26ed836944e9a5152688cfe)
        endif()
        if(NOT EXISTS "${DOOM_SOUNDFONT_DIR}/GeneralUser-GS-LICENSE.txt")
            file(DOWNLOAD
                "https://raw.githubusercontent.com/mrbumpy409/GeneralUser-GS/${DOOM_SOUNDFONT_COMMIT}/documentation/LICENSE.txt"
                "${DOOM_SOUNDFONT_DIR}/GeneralUser-GS-LICENSE.txt")
        endif()
    endif()
    # Renders a WAD's music to WAV files without the game, through either synth:
    # doom-music-render <wad> [-song D_E1M1|all] [-synth opl|sf2] [-sf2 bank.sf2] ...
    add_executable(doom-music-render tests/music_render.c)
    target_link_libraries(doom-music-render PRIVATE doom_music)
    target_include_directories(doom-music-render PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/linuxdoom-1.10")
    # Renders the made-up effects (sparks, dying lamps, glass) after a pistol shot, and the ambient
    # sounds of lamps, screens, liquids and fire, dry and in rooms:
    # doom-sfx-render <wad> [-kind name|ambient|all] [-room dry|room|hall|all] [-rate Hz] [-level 0.6] [-gun on|off] [-out dir]
    # Without -rate, each effect uses the same native rate as its game bank.
    add_executable(doom-sfx-render tests/sfx_render.c platform/audio/impact_synth.c platform/audio/spark_synth.c
        platform/audio/glass_synth.c platform/audio/fracture_synth.c platform/audio/step_synth.c platform/audio/ambient_synth.c platform/audio/machine_synth.c
        platform/audio/liquid_synth.c platform/audio/fire_synth.c platform/audio/flyby_synth.c platform/audio/gore_synth.c platform/audio/hidden_synth.c platform/audio/resample.c platform/audio/reverb.c)
    target_include_directories(doom-sfx-render PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/platform")
    if(NOT WIN32)
        target_link_libraries(doom-sfx-render PRIVATE m)
    endif()
    # The 3D scene, one file per subsystem; scene3d/internal.h holds what they share.
    set(DOOM_SCENE3D_SOURCES
        platform/scene3d/bake_doorways.cpp
        platform/scene3d/room_pulse.cpp
        platform/scene3d/atmosphere.cpp
        platform/scene3d/sky_city.cpp
        platform/scene3d/sky_cloud_field.cpp
        platform/scene3d/sky_cloud_noise.cpp
        platform/scene3d/sky_clouds_bake.cpp
        platform/scene3d/sky_hell.cpp
        platform/scene3d/sky_layers.cpp
        platform/scene3d/sky_light.cpp
        platform/scene3d/sky_overlap.cpp
        platform/scene3d/sky_profiles.cpp
        platform/scene3d/sky_relief.cpp
        platform/scene3d/sky_rock_limit.cpp
        platform/scene3d/sky_spire.cpp
        platform/scene3d/sky_sun_block.cpp
        platform/scene3d/sky_tendrils.cpp
        platform/scene3d/sky_trees.cpp
        platform/scene3d/bake_atlas.cpp
        platform/scene3d/bake_indirect.cpp
        platform/scene3d/bake_lights.cpp
        platform/scene3d/bake_sun.cpp
        platform/scene3d/glass_light.cpp
        platform/scene3d/retro_hud.cpp
        platform/scene3d/blood.cpp
        platform/scene3d/spray.cpp
        platform/scene3d/body_motion.cpp
        platform/scene3d/death_director.cpp
        platform/scene3d/death_falls.cpp
        platform/scene3d/ragdoll.cpp
        platform/scene3d/ragdoll_body.cpp
        platform/scene3d/ragdoll_test.cpp
        platform/scene3d/caustics.cpp
        platform/scene3d/liquid_edges.cpp
        platform/scene3d/embers.cpp
        platform/scene3d/config.cpp
        platform/scene3d/exposure.cpp
        platform/scene3d/deathpack.cpp
        platform/scene3d/geometry.cpp
        platform/scene3d/voxels.cpp
        platform/scene3d/rubble_material.cpp
        platform/scene3d/images.cpp
        platform/scene3d/toxic_waste.cpp
        platform/scene3d/impacts.cpp
        platform/scene3d/lights.cpp
        platform/scene3d/liquids.cpp
        platform/scene3d/loading.cpp
        platform/scene3d/map.cpp
        platform/scene3d/relight.cpp
        platform/scene3d/scene.cpp
        platform/scene3d/secret_dissolve.cpp
        platform/scene3d/teleporter_preview.cpp
        platform/scene3d/handheld_flashlight.cpp
        platform/scene3d/video_wall.cpp
        platform/scene3d/picture_wall.cpp
        platform/scene3d/graffiti.cpp
        platform/scene3d/graffiti_can.cpp
        platform/scene3d/shadows.cpp
        platform/scene3d/shot_lights.cpp
        platform/scene3d/sprite_normals.cpp
        platform/scene3d/surface_lights.cpp
        platform/scene3d/thing_light.cpp
        platform/scene3d/weapon.cpp
        platform/scene3d/wear.cpp
        platform/scene3d/weather.cpp
        platform/scene3d/windows.cpp
    )
    # The SDL_gpu backend that draws it; gpu3d/internal.h holds what its files share.
    set(DOOM_GPU3D_SOURCES
        platform/gpu3d/compute.cpp
        platform/scene3d/gpu_sky_bakes.cpp
        platform/gpu3d/device.cpp
        platform/gpu3d/draw.cpp
        platform/gpu3d/frame.cpp
        platform/gpu3d/loading.cpp
        platform/gpu3d/pipelines.cpp
    )
    if(NOT MSVC)
        # The engine headers' #pragma interface, once per file.
        set_source_files_properties(${DOOM_SCENE3D_SOURCES} ${DOOM_GPU3D_SOURCES} platform/settings_menu.cpp PROPERTIES COMPILE_OPTIONS -Wno-unknown-pragmas)
    endif()
    # The accelerated 3D renderer: SDL_gpu drives Metal on macOS and Vulkan on
    # Linux and Windows (SDL_GPU_DRIVER=vulkan selects MoltenVK on a Mac).
    function(doom_add_renderer target enabled)
        if(NOT enabled)
            return()
        endif()
        target_sources(${target} PRIVATE ${DOOM_SCENE3D_SOURCES} ${DOOM_GPU3D_SOURCES} platform/settings_panel.cpp
            platform/settings_menu.cpp platform/guide_font.cpp platform/video_player.cpp)
        if(WIN32)
            target_link_libraries(${target} PRIVATE mfplat mfreadwrite mfuuid ole32 propsys gdi32)
        endif()
        set_target_properties(${target} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES)
        target_compile_definitions(${target} PRIVATE DOOM_RENDER3D)
    endfunction()
    # Sound in the map for the SDL mixer: room reverb, muffling, the map reads they share, sample playback,
    # and the made-up sounds: impacts and the ambience read from the map's textures.
    set(DOOM_AUDIO_SOURCES platform/rooms.c platform/audio/convolver.c platform/audio/fft.c platform/audio/far_tail.c platform/audio/room_ir.c platform/audio/room_trace.c platform/audio/room_records.c platform/audio/room_grid.c platform/audio/room_tails.c platform/audio/room_reverbs.c platform/audio/hrtf.c
        platform/audio/map.c platform/audio/occlusion.c platform/audio/resample.c platform/audio/reverb.c platform/audio/room.c platform/audio/beyond.c platform/audio/relief.c platform/audio/flyby.c
        platform/audio/treble.c platform/audio/made_bank.c platform/audio/ambience.c platform/audio/ambience_map.c platform/audio/ambience_voices.c platform/audio/acoustic_graph.c platform/audio/steps.c
        platform/audio/impact_synth.c platform/audio/spark_synth.c platform/audio/glass_synth.c platform/audio/fracture_synth.c platform/audio/step_synth.c
        platform/audio/ambient_synth.c platform/audio/machine_synth.c platform/audio/computer_synth.c platform/audio/liquid_synth.c platform/audio/fire_synth.c
        platform/audio/flyby.c platform/audio/flyby_synth.c platform/audio/gore_synth.c platform/audio/hidden_synth.c platform/audio/hidden.c)
    add_executable(doom MACOSX_BUNDLE platform/sdl_main.c platform/i_sdl_video.c
        platform/i_sdl_sound.c platform/i_music.c platform/audio/mixer_music.c platform/i_singleplayer.c ${DOOM_AUDIO_SOURCES}
        platform/i_portable_system.c platform/wad_probe.c)
    target_link_libraries(doom PRIVATE doom_game SDL3::SDL3 doom_music doom_mod_archive)
    if(WIN32)
        enable_language(RC)
        configure_file(platform/app_icon.rc.in "${CMAKE_CURRENT_BINARY_DIR}/app_icon.rc" @ONLY)
        target_sources(doom PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app_icon.rc")
        target_link_libraries(doom PRIVATE ws2_32)
    endif()
    target_compile_definitions(doom PRIVATE DOOM_NATIVE)
    set_target_properties(doom PROPERTIES WIN32_EXECUTABLE TRUE)
    doom_add_renderer(doom ${DOOM_RENDER3D})
    if(APPLE)
        target_sources(doom PRIVATE platform/i_mac_music.c platform/i_wad_launcher.mm)
        set_source_files_properties(platform/i_wad_launcher.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc;-D_DARWIN_C_SOURCE")
        target_link_libraries(doom PRIVATE "-framework AudioToolbox" "-framework CoreFoundation" "-framework Cocoa")
        # The identifier keeps the project's old name: changing it would make
        # macOS treat the app as new and forget the launcher's WAD folder.
        set_target_properties(doom PROPERTIES
            OUTPUT_NAME "Play DOOM"
            OBJCXX_STANDARD 17 OBJCXX_STANDARD_REQUIRED YES
            MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.robongrui.duct-tape-doom"
            MACOSX_BUNDLE_BUNDLE_NAME "Play DOOM"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/platform/Info.plist.in")
        if(DOOM_SOUNDFONT)
            add_custom_command(TARGET doom POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_DIR:doom>/Contents/Resources/soundfonts"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${DOOM_SOUNDFONT_DIR}/GeneralUser-GS.sf2"
                    "${DOOM_SOUNDFONT_DIR}/GeneralUser-GS-LICENSE.txt" "$<TARGET_BUNDLE_DIR:doom>/Contents/Resources/soundfonts")
        endif()
        if(DOOM_GAME_DATA)
            add_custom_command(TARGET doom POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_DIR:doom>/Contents/Resources"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${DOOM_GAME_DATA}"
                    "$<TARGET_BUNDLE_DIR:doom>/Contents/Resources/default.wad")
        endif()
    else()
        if(DOOM_SOUNDFONT)
            add_custom_command(TARGET doom POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:doom>/soundfonts"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${DOOM_SOUNDFONT_DIR}/GeneralUser-GS.sf2"
                    "${DOOM_SOUNDFONT_DIR}/GeneralUser-GS-LICENSE.txt" "$<TARGET_FILE_DIR:doom>/soundfonts")
        endif()
    endif()
    if(NOT APPLE AND DOOM_GAME_DATA)
        add_custom_command(TARGET doom POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${DOOM_GAME_DATA}" "$<TARGET_FILE_DIR:doom>/default.wad")
    endif()
    # Heretic is intentionally omitted from this Doom distribution.
    if(BUILD_TESTING)
        add_executable(doom-lag-indicator-tests tests/lag_indicator.cpp)
        target_compile_features(doom-lag-indicator-tests PRIVATE cxx_std_17)
        add_test(NAME lag-indicator COMMAND doom-lag-indicator-tests)
        add_executable(doom-romero-notes-tests tests/romero_notes.cpp)
        target_compile_features(doom-romero-notes-tests PRIVATE cxx_std_17)
        add_test(NAME romero-commentary COMMAND doom-romero-notes-tests)
        add_executable(doom-menu-birthday-tests tests/menu_birthdays.c)
        if(WIN32)
            add_executable(doom-video-tests tests/video_player.cpp platform/video_player.cpp)
            target_compile_features(doom-video-tests PRIVATE cxx_std_17)
            target_link_libraries(doom-video-tests PRIVATE SDL3::SDL3 mfplat mfreadwrite mfuuid ole32 propsys)
        endif()
        add_test(NAME main-menu-birthdays COMMAND doom-menu-birthday-tests)
        add_executable(doom-movement-audio-tests tests/movement_audio.c
            platform/audio/resample.c platform/audio/treble.c platform/audio/step_synth.c)
        target_include_directories(doom-movement-audio-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/linuxdoom-1.10"
            "${CMAKE_CURRENT_SOURCE_DIR}/platform/audio")
        target_link_libraries(doom-movement-audio-tests PRIVATE SDL3::SDL3 doom_options)
        if(NOT WIN32)
            target_link_libraries(doom-movement-audio-tests PRIVATE m)
        endif()
        add_test(NAME movement-audio-routing COMMAND doom-movement-audio-tests)
        function(doom_add_smoke target game renderer)
            add_executable(${target} ${ARGN} platform/i_sdl_video.c
                platform/i_sdl_sound.c platform/i_music.c platform/audio/mixer_music.c platform/i_singleplayer.c ${DOOM_AUDIO_SOURCES}
                platform/i_portable_system.c)
            target_compile_definitions(${target} PRIVATE DOOM_TEST_DRIVER)
            target_link_libraries(${target} PRIVATE ${game} SDL3::SDL3 doom_music doom_mod_archive)
            if(WIN32)
                target_link_libraries(${target} PRIVATE ws2_32)
            endif()
            doom_add_renderer(${target} ${renderer})
            if(APPLE)
                target_sources(${target} PRIVATE platform/i_mac_music.c)
                target_link_libraries(${target} PRIVATE "-framework AudioToolbox" "-framework CoreFoundation")
            endif()
        endfunction()
        # Plays every map of a WAD and reports slow views and their causes:
        # doom-perf-smoke <iwad> [-maps MAP01,MAP02] [-spacing units] [-budget ms]
        if(DOOM_RENDER3D)
            doom_add_smoke(doom-lan-smoke doom_game ON tests/lan_smoke.c)
            doom_add_smoke(doom-perf-smoke doom_game ON tests/perf_smoke.c)
            doom_add_smoke(doom-glass-smoke doom_game ON tests/glass_smoke.cpp)
            add_executable(doom-glass-fracture-tests tests/glass_fracture.cpp)
            target_compile_features(doom-glass-fracture-tests PRIVATE cxx_std_17)
            add_test(NAME glass-fracture-geometry COMMAND doom-glass-fracture-tests)
        endif()
    endif()
    if(BUILD_TESTING AND DOOM_GAME_DATA)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data")
        doom_add_smoke(doom-native-smoke doom_game OFF tests/native_smoke.c)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/adaptive-data")
        add_test(NAME native-adaptive-ai COMMAND doom-native-smoke "${DOOM_GAME_DATA}")
        set_tests_properties(native-adaptive-ai PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/adaptive-data"
            ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;DOOM_TEST_ADAPTIVE=1"
            TIMEOUT 30 LABELS game)
        add_test(NAME native-gameplay-save-load COMMAND doom-native-smoke "${DOOM_GAME_DATA}")
        set_tests_properties(native-gameplay-save-load PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
            ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy"
            TIMEOUT 30 LABELS game)
        if(DOOM_TEST_GPU)
            doom_add_smoke(doom-gpu-smoke doom_game ON tests/native_smoke.c)
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/netmode-data")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/netmode-data/test.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nsecret_dissolve 0\nbreakable_walls 0\nimpact_dents 0\n")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/uv-fast-data")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/uv-fast-data/test.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nsecret_dissolve 0\nbreakable_walls 0\nimpact_dents 0\n")
            add_test(NAME gpu-ultra-violence-ii COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-ultra-violence-ii PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/uv-fast-data"
                ENVIRONMENT "DOOM_TEST_UV_FAST=1" TIMEOUT 90 PASS_REGULAR_EXPRESSION "PASS Ultra-Violence II:")
            add_test(NAME gpu-netmode-respawn COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-netmode-respawn PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/netmode-data"
                ENVIRONMENT "DOOM_TEST_NETMODE_RESPAWN=1" TIMEOUT 60 PASS_REGULAR_EXPRESSION "PASS netmode respawn:")
            # West and south starts exercise the upper half of the angle table.
            foreach(map IN ITEMS 4 7)
                set(respawn_dir "${CMAKE_CURRENT_BINARY_DIR}/netmode-data/e1m${map}")
                file(MAKE_DIRECTORY "${respawn_dir}")
                add_test(NAME gpu-netmode-respawn-e1m${map} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -solidmaps -graphics ../test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
                set_tests_properties(gpu-netmode-respawn-e1m${map} PROPERTIES WORKING_DIRECTORY "${respawn_dir}"
                    ENVIRONMENT "DOOM_TEST_NETMODE_RESPAWN=1;DOOM_TEST_MAP=${map}" TIMEOUT 90
                    PASS_REGULAR_EXPRESSION "PASS netmode respawn:")
            endforeach()
            add_test(NAME gpu-key-bindings COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics smoke-graphics.cfg -nosound -window)
            set_tests_properties(gpu-key-bindings PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_BINDINGS=1" TIMEOUT 60 PASS_REGULAR_EXPRESSION "PASS controls menu:")
            add_test(NAME gpu-solid-sight-routing COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics smoke-graphics.cfg -nosound -window)
            set_tests_properties(gpu-solid-sight-routing PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_SIGHT_ROUTING=1" TIMEOUT 60 PASS_REGULAR_EXPRESSION "PASS solid sight routing:")
            add_test(NAME gpu-pickup-lights COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics smoke-graphics.cfg -nosound -window)
            set_tests_properties(gpu-pickup-lights PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_KEY_LIGHTS=1" TIMEOUT 60 PASS_REGULAR_EXPRESSION "both bonus lights passed:")
            add_test(NAME gpu-corner-peek-keyboard COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics smoke-graphics.cfg -nosound -window)
            set_tests_properties(gpu-corner-peek-keyboard PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_PEEK=1" TIMEOUT 60)
            add_test(NAME gpu-keyed-door-shields COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -warp 1 2 -solidmaps -graphics smoke-graphics.cfg -nosound -window)
            set_tests_properties(gpu-keyed-door-shields PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_KEYED_SHIELDS=1;DOOM_TEST_MAP=2" TIMEOUT 60 PASS_REGULAR_EXPRESSION "PASS keyed door shields:")
            add_test(NAME gpu-sprite-flinch-grounding COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window)
            set_tests_properties(gpu-sprite-flinch-grounding PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_SPRITE_FLINCH_GROUNDING=1" TIMEOUT 60 PASS_REGULAR_EXPRESSION "PASS sprite flinch grounding:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/toxic-waste-data")
            add_test(NAME gpu-toxic-barrel-waste COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -nosound -window)
            set_tests_properties(gpu-toxic-barrel-waste PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/toxic-waste-data"
                ENVIRONMENT "DOOM_TEST_TOXIC_WASTE=1" TIMEOUT 90 PASS_REGULAR_EXPRESSION "PASS toxic barrel waste:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/credits-data")
            add_test(NAME gpu-credits COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -nosound -window)
            set_tests_properties(gpu-credits PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/credits-data"
                ENVIRONMENT "DOOM_TEST_CREDITS=1" TIMEOUT 90 PASS_REGULAR_EXPRESSION "PASS F7 credits:")
            add_test(NAME gpu-patch-notes COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window)
            set_tests_properties(gpu-patch-notes PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_PATCH_NOTES=1" TIMEOUT 60 PASS_REGULAR_EXPRESSION "PASS F6 patch notes:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/hsv-dither-data")
            add_test(NAME gpu-hsv-dither COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window)
            set_tests_properties(gpu-hsv-dither PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/hsv-dither-data"
                ENVIRONMENT "DOOM_TEST_HSV_DITHER=1" TIMEOUT 90 PASS_REGULAR_EXPRESSION "PASS HSV rendering:")
            add_test(NAME gpu-stock-sky-artwork COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window)
            set_tests_properties(gpu-stock-sky-artwork PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_SKY_ARTWORK=0" TIMEOUT 60 PASS_REGULAR_EXPRESSION "PASS sky artwork:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/quiet-highlights-data")
            add_test(NAME gpu-quiet-highlights COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -nosound -window -render3d)
            set_tests_properties(gpu-quiet-highlights PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/quiet-highlights-data"
                ENVIRONMENT "DOOM_TEST_QUIET_HIGHLIGHTS=1" TIMEOUT 60 PASS_REGULAR_EXPRESSION "PASS quiet highlights")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/run-highlights-data")
            add_test(NAME gpu-run-highlights COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -nosound -window -render3d)
            set_tests_properties(gpu-run-highlights PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/run-highlights-data"
                ENVIRONMENT "DOOM_TEST_HIGHLIGHTS=1" TIMEOUT 60 PASS_REGULAR_EXPRESSION "PASS run highlights")
            add_test(NAME gpu-console COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics smoke-graphics.cfg -nosound -window)
            set_tests_properties(gpu-console PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_CONSOLE=1" TIMEOUT 60)
            add_test(NAME gpu-options-home COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window)
            set_tests_properties(gpu-options-home PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_ENV_MENU=1" TIMEOUT 90
                PASS_REGULAR_EXPRESSION "PASS simple F4 home")
            add_test(NAME gpu-settings-search COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics smoke-graphics.cfg -nosound -window)
            set_tests_properties(gpu-settings-search PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data"
                ENVIRONMENT "DOOM_TEST_ENV_MENU=1;DOOM_TEST_F4_SEARCH=1" TIMEOUT 60)
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/controller-gesture-data")
            add_test(NAME gpu-controller-gestures COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -fluidweapons "${CMAKE_CURRENT_SOURCE_DIR}/../launcher/mods/FluidWeapons.pk3"
                -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-controller-gestures PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/controller-gesture-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_CONTROLLER_GESTURE=1" PASS_REGULAR_EXPRESSION "PASS controller gestures:")
            foreach(rocket_style RANGE 0 1)
                file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/rocket-fire-${rocket_style}")
                add_test(NAME gpu-rocket-fire-${rocket_style} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -nosound -window -rendercheck rocket-fire.png -rendertic 10000000)
                set_tests_properties(gpu-rocket-fire-${rocket_style} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/rocket-fire-${rocket_style}" TIMEOUT 90
                    ENVIRONMENT "DOOM_TEST_ROCKET_FIRE_VIEW=${rocket_style}" PASS_REGULAR_EXPRESSION "PASS rocket fire billboard:")
            endforeach()
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/rocket-fire-rear")
            add_test(NAME gpu-rocket-fire-rear COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window -rendercheck rocket-fire.png -rendertic 10000000)
            set_tests_properties(gpu-rocket-fire-rear PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/rocket-fire-rear" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_ROCKET_FIRE_VIEW=1;DOOM_TEST_ROCKET_FIRE_REAR=1" PASS_REGULAR_EXPRESSION "PASS rocket fire billboard:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/sliding-door-data")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/moving-door-data")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data/test.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nbreakable_walls 1\ndestruction2 1\n")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/kamehameha-data")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/kamehameha-data/test.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nbreakable_walls 1\ndestruction2 1\n")
            add_test(NAME gpu-rocket-actor-ground COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window)
            set_tests_properties(gpu-rocket-actor-ground PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data"
                TIMEOUT 90 ENVIRONMENT "DOOM_TEST_ACTOR_GROUND=1"
                PASS_REGULAR_EXPRESSION "PASS actor ground impacts: rockets only")
            add_test(NAME gpu-kamehameha COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window)
            set_tests_properties(gpu-kamehameha PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/kamehameha-data"
                TIMEOUT 90 ENVIRONMENT "DOOM_TEST_KAMEHAMEHA=1" PASS_REGULAR_EXPRESSION "PASS Kamehameha timed charge")
            add_test(NAME gpu-crater-sections COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000 -testcratersections -verifycratersections)
            set_tests_properties(gpu-crater-sections PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data"
                TIMEOUT 90 PASS_REGULAR_EXPRESSION "PASS crater section reuse:")
            add_test(NAME gpu-staged-skins COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000 -teststagedskins -verifystagedskins)
            set_tests_properties(gpu-staged-skins PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data"
                TIMEOUT 90 PASS_REGULAR_EXPRESSION "PASS staged wall/floor clipping:")
            add_test(NAME gpu-destruction2 COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-destruction2 PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data"
                TIMEOUT 90 ENVIRONMENT "DOOM_TEST_DESTRUCTION2=1" PASS_REGULAR_EXPRESSION "PASS Destruction 2.0:")
            add_test(NAME gpu-destruction2-rewind COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window)
            set_tests_properties(gpu-destruction2-rewind PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data"
                TIMEOUT 90 ENVIRONMENT "DOOM_TEST_REWIND=1")
            add_test(NAME gpu-background-destruction COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000 -profilesolid)
            set_tests_properties(gpu-background-destruction PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data"
                TIMEOUT 90 ENVIRONMENT "DOOM_TEST_BACKGROUND_BLASTS=1" PASS_REGULAR_EXPRESSION "PASS background destruction:")
            add_test(NAME gpu-destruction2-third-rocket COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-destruction2-third-rocket PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data"
                TIMEOUT 90 ENVIRONMENT "DOOM_TEST_THIRD_ROCKET=1" PASS_REGULAR_EXPRESSION "PASS 2.0 third-rocket blowout:")
            add_test(NAME gpu-destruction2-save-load COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window)
            set_tests_properties(gpu-destruction2-save-load PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data"
                TIMEOUT 90)
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/moving-door-data/test.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nsliding_doors 0\nbreakable_walls 1\nsecret_dissolve 0\n")
            add_test(NAME gpu-moving-door-damage COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-moving-door-damage PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/moving-door-data"
                TIMEOUT 90 ENVIRONMENT "DOOM_TEST_MOVING_DOOR=1" PASS_REGULAR_EXPRESSION "PASS moving door damage:")
            add_test(NAME gpu-destruction2-moving-door COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-destruction2-moving-door PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/destruction2-data"
                TIMEOUT 90 ENVIRONMENT "DOOM_TEST_MOVING_DOOR=1" PASS_REGULAR_EXPRESSION "PASS moving door damage:")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/sliding-door-data/sliding.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nsecret_dissolve 0\n")
            add_test(NAME gpu-sliding-doors COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -solidmaps -graphics sliding.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-sliding-doors PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/sliding-door-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_SLIDING_DOORS=1" PASS_REGULAR_EXPRESSION "PASS sliding doors native:")
            foreach(door_sector IN ITEMS 83 85)
                file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/sliding-door-${door_sector}")
                file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/sliding-door-${door_sector}/sliding.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nsecret_dissolve 0\n")
                add_test(NAME gpu-sliding-door-${door_sector} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -solidmaps -graphics sliding.cfg -nosound -window -rendercheck door.png -rendertic 10000000)
                set_tests_properties(gpu-sliding-door-${door_sector} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/sliding-door-${door_sector}" TIMEOUT 90
                    ENVIRONMENT "DOOM_TEST_SLIDING_DOORS=1;DOOM_TEST_SLIDING_SECTOR=${door_sector}"
                    PASS_REGULAR_EXPRESSION "PASS sliding doors native:")
            endforeach()
            foreach(boss_episode RANGE 1 4)
                file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/boss-health-${boss_episode}")
                add_test(NAME gpu-boss-health-${boss_episode} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -nosound -window -rendercheck boss-health.png -rendertic 10000000)
                set_tests_properties(gpu-boss-health-${boss_episode} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/boss-health-${boss_episode}" TIMEOUT 90
                    ENVIRONMENT "DOOM_TEST_BOSS_HEALTH=1;DOOM_TEST_EPISODE=${boss_episode};DOOM_TEST_MAP=8"
                    PASS_REGULAR_EXPRESSION "PASS boss health E")
            endforeach()
            foreach(phase_episode RANGE 1 4)
                file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/boss-phase-${phase_episode}")
                add_test(NAME gpu-boss-phase-${phase_episode} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -nosound -window -rendercheck boss-phase.png -rendertic 10000000)
                set_tests_properties(gpu-boss-phase-${phase_episode} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/boss-phase-${phase_episode}" TIMEOUT 90
                    ENVIRONMENT "DOOM_TEST_BOSS_PHASE=1;DOOM_TEST_EPISODE=${phase_episode};DOOM_TEST_MAP=8"
                    PASS_REGULAR_EXPRESSION "PASS boss second phase:")
            endforeach()
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/boss-phase-replay")
            add_test(NAME gpu-boss-phase-replay COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -solidmaps -nosound -window)
            set_tests_properties(gpu-boss-phase-replay PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/boss-phase-replay" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RUN_REPLAY=1;DOOM_TEST_PHASE_REPLAY=1" PASS_REGULAR_EXPRESSION "PASS clean run:")
            foreach(guardian_episode IN ITEMS 3 4)
                file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/spider-guardians-${guardian_episode}")
                add_test(NAME gpu-spider-guardians-${guardian_episode} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -nosound -window -rendercheck spider-guardians.png -rendertic 10000000)
                set_tests_properties(gpu-spider-guardians-${guardian_episode} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/spider-guardians-${guardian_episode}" TIMEOUT 90
                    ENVIRONMENT "DOOM_TEST_SPIDER_GUARDIANS=1;DOOM_TEST_EPISODE=${guardian_episode};DOOM_TEST_MAP=8"
                    PASS_REGULAR_EXPRESSION "PASS Spider guardians:")
            endforeach()
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tuin-brand-data")
            add_test(NAME gpu-tuin-engine-brand COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window -rendercheck tuin-engine-main-menu.png -rendertic 10000000)
            set_tests_properties(gpu-tuin-engine-brand PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tuin-brand-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_ENGINE_BRAND=1" PASS_REGULAR_EXPRESSION "PASS Tuin Engine branding:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/blood-stress-data")
            add_test(NAME gpu-blood-stress COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-blood-stress PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/blood-stress-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_BLOOD_STRESS=1" PASS_REGULAR_EXPRESSION "PASS blood stress:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/retro-blood-data")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/retro-blood-data/splats.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nhud_style 4\n")
            add_test(NAME gpu-enhanced-liquids COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics splats.cfg -nosound -window -rendercheck liquid-test.png -rendertic 10000000)
            set_tests_properties(gpu-enhanced-liquids PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/retro-blood-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_LTP=FWATER1;DOOM_TEST_LTP_SPLASH=1"
                PASS_REGULAR_EXPRESSION "PASS liquid material FWATER1 enabled 1")
            add_test(NAME gpu-doomretro-splats COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics splats.cfg -nosound -window -rendercheck retro-splat-view.png -rendertic 10000000)
            set_tests_properties(gpu-doomretro-splats PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/retro-blood-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RETRO_SPLAT_VIEW=1" PASS_REGULAR_EXPRESSION "PASS Retro splat rendering:")
            add_test(NAME gpu-doomretro-splats-dim COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics splats.cfg -nosound -window -rendercheck retro-splat-dim.png -rendertic 10000000)
            set_tests_properties(gpu-doomretro-splats-dim PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/retro-blood-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RETRO_SPLAT_VIEW=1;DOOM_TEST_SPLAT_DIM=1"
                PASS_REGULAR_EXPRESSION "PASS Dim floor blood:")
            foreach(tint blue green)
                add_test(NAME gpu-doomretro-splats-${tint} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -graphics splats.cfg -nosound -window -rendercheck retro-splat-${tint}.png -rendertic 10000000)
                set_tests_properties(gpu-doomretro-splats-${tint} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/retro-blood-data" TIMEOUT 90
                    ENVIRONMENT "DOOM_TEST_RETRO_SPLAT_VIEW=1;DOOM_TEST_SPLAT_TINT=${tint}"
                    PASS_REGULAR_EXPRESSION "PASS Retro splat rendering:")
            endforeach()
            add_test(NAME gpu-doomretro-splats-down COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics splats.cfg -nosound -window -rendercheck retro-splat-down.png -rendertic 10000000)
            set_tests_properties(gpu-doomretro-splats-down PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/retro-blood-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RETRO_SPLAT_VIEW=1;DOOM_TEST_RETRO_SPLAT_LOOK=-1.05"
                PASS_REGULAR_EXPRESSION "PASS Retro splat rendering:")
            add_test(NAME gpu-doomretro-blood COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window -rendercheck doomretro-blood.png -rendertic 10000000)
            set_tests_properties(gpu-doomretro-blood PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/retro-blood-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RETRO_BLOOD=1" PASS_REGULAR_EXPRESSION "PASS Doom Retro blood:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/retro-replay-data")
            add_test(NAME gpu-doomretro-replay COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -nosound -window)
            set_tests_properties(gpu-doomretro-replay PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/retro-replay-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RUN_REPLAY=1;DOOM_TEST_RETRO_REPLAY=1"
                PASS_REGULAR_EXPRESSION "PASS clean run:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/berserk-data")
            add_test(NAME gpu-timed-berserk COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -nosound -window -rendercheck timed-berserk.png -rendertic 10000000)
            set_tests_properties(gpu-timed-berserk PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/berserk-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_TIMED_BERSERK=1" PASS_REGULAR_EXPRESSION "PASS timed Berserk:")
            add_test(NAME gpu-timed-berserk-fluid COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -fluidweapons "${CMAKE_CURRENT_SOURCE_DIR}/../launcher/mods/FluidWeapons.pk3"
                -nosound -window -rendercheck timed-berserk-fluid.png -rendertic 10000000)
            set_tests_properties(gpu-timed-berserk-fluid PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/berserk-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_TIMED_BERSERK=1" PASS_REGULAR_EXPRESSION "PASS timed Berserk:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/berserk-replay-data")
            add_test(NAME gpu-timed-berserk-replay COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -nosound -window)
            set_tests_properties(gpu-timed-berserk-replay PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/berserk-replay-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RUN_REPLAY=1;DOOM_TEST_BERSERK_REPLAY=1"
                PASS_REGULAR_EXPRESSION "PASS clean run:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/romero-data")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/romero-data/notes.cfg"
                "romero_commentary 1\nstartup_guide 0\naccelerated 1\nfullscreen 0\nmodern_hud 1\n")
            add_test(NAME gpu-romero-commentary COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics notes.cfg -nosound -window -rendercheck romero-notes.png -rendertic 10000000)
            set_tests_properties(gpu-romero-commentary PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/romero-data" TIMEOUT 60
                ENVIRONMENT "DOOM_TEST_ROMERO_NOTES=1" PASS_REGULAR_EXPRESSION "PASS Romero integration:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/secret-dissolve-data")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/secret-dissolve-data/test.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nsecret_dissolve 0\n")
            foreach(secret_split IN ITEMS 0 1)
                file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/secret-dissolve-data/ground-${secret_split}.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\nsecret_dissolve 1\nsliding_doors ${secret_split}\n")
                add_test(NAME gpu-secret-grounding-${secret_split} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -solidmaps -graphics ground-${secret_split}.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
                set_tests_properties(gpu-secret-grounding-${secret_split} PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/secret-dissolve-data"
                    TIMEOUT 60 ENVIRONMENT "DOOM_TEST_SECRET_GROUNDING=1" PASS_REGULAR_EXPRESSION "PASS secret grounding:")
            endforeach()
            add_test(NAME gpu-secret-dissolve COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics test.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-secret-dissolve PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/secret-dissolve-data"
                TIMEOUT 60 ENVIRONMENT "DOOM_TEST_SECRET_DISSOLVE=1" PASS_REGULAR_EXPRESSION "PASS secret dissolve:")
            foreach(secret_split IN ITEMS 0 1)
                file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/secret-dissolve-data/e1m2-${secret_split}.cfg"
                    "accelerated 1\nstartup_guide 0\nfullscreen 0\nsecret_dissolve 0\nsliding_doors ${secret_split}\n")
                add_test(NAME gpu-secret-dissolve-e1m2-${secret_split} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -solidmaps -graphics e1m2-${secret_split}.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
                set_tests_properties(gpu-secret-dissolve-e1m2-${secret_split} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/secret-dissolve-data" TIMEOUT 60
                    ENVIRONMENT "DOOM_TEST_SECRET_DISSOLVE=1;DOOM_TEST_MAP=2" PASS_REGULAR_EXPRESSION "PASS secret dissolve:")
            endforeach()
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data/preview.cfg"
                "startup_guide 0\nteleporter_previews 1\naccelerated 1\nfullscreen 0\n")
            foreach(teleporter_map IN ITEMS "2;1" "3;6")
                list(GET teleporter_map 0 teleporter_episode)
                list(GET teleporter_map 1 teleporter_number)
                add_test(NAME gpu-teleporter-preview-${teleporter_episode} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -graphics preview.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
                set_tests_properties(gpu-teleporter-preview-${teleporter_episode} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data" TIMEOUT 60
                    ENVIRONMENT "DOOM_TEST_TELEPORT_PREVIEW=1;DOOM_TEST_EPISODE=${teleporter_episode};DOOM_TEST_MAP=${teleporter_number}"
                    PASS_REGULAR_EXPRESSION "PASS teleporter preview:")
            endforeach()
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/guide-data")
            add_test(NAME gpu-handheld-flashlight COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics preview.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-handheld-flashlight PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data" TIMEOUT 60
                ENVIRONMENT "DOOM_TEST_HANDHELD_FLASHLIGHT=1"
                PASS_REGULAR_EXPRESSION "PASS handheld flashlight:")
            add_test(NAME gpu-handheld-flashlight-replay COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics preview.cfg -nosound -window)
            set_tests_properties(gpu-handheld-flashlight-replay PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RUN_REPLAY=1;DOOM_TEST_FLASHLIGHT_REPLAY=1"
                PASS_REGULAR_EXPRESSION "PASS clean run:")
            add_test(NAME gpu-quake-rocket-impact COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics preview.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
            set_tests_properties(gpu-quake-rocket-impact PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_QUAKE_ROCKET=1"
                PASS_REGULAR_EXPRESSION "PASS Quake rocket explosions:")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data/dents.cfg"
                "startup_guide 0\naccelerated 1\nfullscreen 0\nwidescreen 1\nhud_style 3\n")
            add_test(NAME gpu-carved-dent-lit-colours COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics dents.cfg -nosound -window -rendercheck dent-lit-wall.png -rendertic 30)
            set_tests_properties(gpu-carved-dent-lit-colours PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_IMPACT_DENTS=1;DOOM_TEST_IMPACT_DENTS_VIEW=1;DOOM_TEST_DENT_WALL_VIEW=1;DOOM_TEST_DENT_LIGHT_VIEW=1;DOOM_TEST_DENT_PIXELS=1"
                PASS_REGULAR_EXPRESSION "PASS carved dent pixels:")
            add_test(NAME gpu-carved-impact-dents COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics preview.cfg -nosound -window)
            set_tests_properties(gpu-carved-impact-dents PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_IMPACT_DENTS=1"
                PASS_REGULAR_EXPRESSION "PASS carved impact dents:")
            add_test(NAME gpu-retro-huds COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics preview.cfg -nosound -window)
            set_tests_properties(gpu-retro-huds PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RETRO_HUD=1"
                PASS_REGULAR_EXPRESSION "PASS Retro HUDs:")
            add_test(NAME gpu-hit-blood-colours COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics preview.cfg -nosound -window)
            set_tests_properties(gpu-hit-blood-colours PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/teleporter-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_HIT_BLOOD_COLOURS=1"
                PASS_REGULAR_EXPRESSION "PASS hit blood colours:")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/guide-data/guide.cfg"
                "startup_guide 1\nbullet_time 1\nrewind 1\naccelerated 1\nfullscreen 0\n")
            add_test(NAME gpu-startup-guide COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics guide.cfg -nosound -window -rendercheck guide.png -renderguide -rendertic 10000000)
            set_tests_properties(gpu-startup-guide PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/guide-data" TIMEOUT 60
                ENVIRONMENT "DOOM_TEST_STARTUP_GUIDE=1" PASS_REGULAR_EXPRESSION "PASS startup guide:")
            add_test(NAME gpu-startup-guide-main-menu COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                -graphics guide.cfg -nosound -window -rendercheck guide-menu.png -renderguide -rendertic 10000000)
            set_tests_properties(gpu-startup-guide-main-menu PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/guide-data" TIMEOUT 60
                ENVIRONMENT "DOOM_TEST_STARTUP_GUIDE=1;DOOM_TEST_MENU=1"
                PASS_REGULAR_EXPRESSION "PASS startup guide:")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/guide-input-data")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/guide-input-data/input.cfg" "accelerated 1\nstartup_guide 0\nfullscreen 0\npda 1\n")
            foreach(guide_context IN ITEMS game menu)
                add_test(NAME gpu-guide-sdl-${guide_context} COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -graphics input.cfg -nosound -window -rendercheck unused.png -rendertic 10000000)
                set_tests_properties(gpu-guide-sdl-${guide_context} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/guide-input-data" TIMEOUT 60
                    ENVIRONMENT "DOOM_TEST_GUIDE_HOTKEY=1" PASS_REGULAR_EXPRESSION "PASS SDL guide hotkey:")
                if(guide_context STREQUAL "menu")
                    set_tests_properties(gpu-guide-sdl-${guide_context} PROPERTIES ENVIRONMENT "DOOM_TEST_GUIDE_HOTKEY=1;DOOM_TEST_MENU=1")
                endif()
            endforeach()
            # Match the bundled launcher: -fluidmonsters is a boolean switch;
            # only -fluidweapons consumes a PK3 filename.
            set(DOOM_REPLAY_PACKS "${CMAKE_CURRENT_SOURCE_DIR}/../launcher/mods")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/shotty-replay-data")
            add_test(NAME gpu-shotty-replay COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -nosound -window)
            set_tests_properties(gpu-shotty-replay PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/shotty-replay-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_RUN_REPLAY=1;DOOM_TEST_SHOTTY_REPLAY=1"
                PASS_REGULAR_EXPRESSION "PASS clean run:")
            if(EXISTS "${DOOM_REPLAY_PACKS}/FluidWeapons.pk3")
                file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/clean-run-data")
                add_test(NAME gpu-clean-run-bundled-launcher COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}"
                    -solidmaps -uzmovement -fluidmonsters
                    -fluidweapons "${DOOM_REPLAY_PACKS}/FluidWeapons.pk3"
                    -modsounds "${DOOM_REPLAY_PACKS}/FluidWeapons.pk3" "${DOOM_REPLAY_PACKS}/FluidWeapons-SFX.pk3"
                    -fluid-sounds -weaponinterpolation -nosound -window)
                set_tests_properties(gpu-clean-run-bundled-launcher PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/clean-run-data" TIMEOUT 90
                    ENVIRONMENT "DOOM_TEST_RUN_REPLAY=1;DOOM_TEST_WITH_MONSTERS=1"
                    PASS_REGULAR_EXPRESSION "PASS clean run:" LABELS game)
            endif()
            doom_add_smoke(doom-startup-smoke doom_game ON platform/sdl_main.c platform/wad_probe.c tests/native_smoke.c)
            target_compile_definitions(doom-startup-smoke PRIVATE DOOM_TEST_REAL_STARTUP)
            add_test(NAME gpu-gameplay-save-load COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}")
            add_test(NAME gpu-full-rewind COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -nosound -window)
            set_tests_properties(gpu-full-rewind PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_REWIND=1")
            add_test(NAME gpu-quake-explosion-rewind COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -nosound -window)
            set_tests_properties(gpu-quake-explosion-rewind PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data" TIMEOUT 90
                ENVIRONMENT "DOOM_TEST_REWIND=1;DOOM_TEST_QUAKE_EFFECT_REWIND=1"
                PASS_REGULAR_EXPRESSION "PASS Quake explosion rewind:")
            add_test(NAME gpu-weapon-interpolation-save-load COMMAND doom-gpu-smoke "${DOOM_GAME_DATA}" -weaponinterpolation)
            set_tests_properties(gpu-weapon-interpolation-save-load PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data" TIMEOUT 60)
            set_tests_properties(gpu-gameplay-save-load PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data" TIMEOUT 60)
            # One map, coarsely: checks the profiling path, not the timings.
            add_test(NAME gpu-performance-smoke COMMAND doom-perf-smoke "${DOOM_GAME_DATA}" -maps E1M1,MAP01 -spacing 1024
                -out perf-smoke -graphics smoke-graphics.cfg)
            set_tests_properties(gpu-performance-smoke PROPERTIES
                WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/smoke-data" TIMEOUT 120)
        endif()
    endif()
endif()

# platform/gpu_shaders.h is generated from platform/shaders and committed;
# `cmake --build <dir> --target doom-gpu-shaders` regenerates it.
find_program(DOOM_GLSLANG glslangValidator)
find_program(DOOM_SPIRV_CROSS spirv-cross)
if(DOOM_GLSLANG AND DOOM_SPIRV_CROSS)
    file(GLOB_RECURSE DOOM_SHADER_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/shaders/*")
    add_custom_command(OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/platform/gpu_shaders.h"
        COMMAND ${CMAKE_COMMAND} -DGLSLANG=${DOOM_GLSLANG} -DSPIRV_CROSS=${DOOM_SPIRV_CROSS} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/gpu-shaders
            -P ${CMAKE_CURRENT_SOURCE_DIR}/scripts/compile_gpu_shaders.cmake
        DEPENDS ${DOOM_SHADER_SOURCES} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/compile_gpu_shaders.cmake"
        COMMENT "Regenerating platform/gpu_shaders.h")
    add_custom_target(doom-gpu-shaders DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/platform/gpu_shaders.h")
    foreach(renderer_target doom doom-perf-smoke doom-gpu-smoke)
        if(TARGET ${renderer_target})
            add_dependencies(${renderer_target} doom-gpu-shaders)
        endif()
    endforeach()
endif()

if(DOOM_BUILD_X11)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "The historical X11/OSS backend is Linux-only; use the portable targets here")
    endif()
    find_package(X11 REQUIRED)
    if(NOT X11_Xext_FOUND)
        message(FATAL_ERROR "The historical backend requires Xext development files")
    endif()
    add_executable(doom-x11 linuxdoom-1.10/i_main.c linuxdoom-1.10/i_net.c
        linuxdoom-1.10/i_sound.c linuxdoom-1.10/i_video.c platform/i_portable_system.c)
    target_compile_definitions(doom-x11 PRIVATE LINUX)
    target_include_directories(doom-x11 PRIVATE ${X11_INCLUDE_DIR})
    target_link_libraries(doom-x11 PRIVATE doom_core ${X11_LIBRARIES} ${X11_Xext_LIB})
endif()

if(BUILD_TESTING)
    enable_language(CXX)
    add_executable(doom-time-controls-tests tests/time_controls.cpp)
    target_compile_features(doom-time-controls-tests PRIVATE cxx_std_17)
    add_test(NAME time-controls COMMAND doom-time-controls-tests)
    add_executable(doom-weapon-transform-tests tests/weapon_transform.cpp)
    target_compile_features(doom-weapon-transform-tests PRIVATE cxx_std_17)
    add_test(NAME weapon-transform-interpolation COMMAND doom-weapon-transform-tests)
    add_executable(doom-completion-notice-tests tests/completion_notices.cpp)
    target_compile_features(doom-completion-notice-tests PRIVATE cxx_std_17)
    add_test(NAME completion-notices COMMAND doom-completion-notice-tests)
    add_executable(doom-mod-archive-tests tests/mod_archive.cpp)
    target_link_libraries(doom-mod-archive-tests PRIVATE doom_mod_archive)
    add_test(NAME mod-archive-paths COMMAND doom-mod-archive-tests)
    add_executable(doom-mod-sounddefs-tests tests/mod_sounddefs.cpp)
    target_link_libraries(doom-mod-sounddefs-tests PRIVATE doom_mod_archive)
    add_test(NAME mod-sounddefs COMMAND doom-mod-sounddefs-tests)
    add_executable(doom-mod-audio-tests tests/mod_audio.cpp)
    target_link_libraries(doom-mod-audio-tests PRIVATE doom_mod_archive)
    add_test(NAME mod-audio-decode COMMAND doom-mod-audio-tests)
    add_executable(doom-mod-textures-tests tests/mod_textures.cpp)
    target_link_libraries(doom-mod-textures-tests PRIVATE doom_mod_archive)
    add_test(NAME mod-textures COMMAND doom-mod-textures-tests)
    add_executable(doom-monster-scan-tests tests/monster_scan.cpp)
    target_compile_features(doom-monster-scan-tests PRIVATE cxx_std_17)
    add_test(NAME monster-scan-discovery COMMAND doom-monster-scan-tests)
    add_executable(doom-fluid-weapons-tests tests/fluid_weapons.cpp)
    target_compile_definitions(doom-fluid-weapons-tests PRIVATE DOOM_FLUID_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/fluid-103")
    target_link_libraries(doom-fluid-weapons-tests PRIVATE doom_mod_archive)
    add_test(NAME fluid-weapons COMMAND doom-fluid-weapons-tests)
    add_executable(doom-baked-lighting-tests tests/baked_lighting.cpp)
    add_executable(doom-frame-worker-tests tests/frame_workers.cpp)
    find_package(Threads REQUIRED)
    target_compile_features(doom-frame-worker-tests PRIVATE cxx_std_17)
    target_link_libraries(doom-frame-worker-tests PRIVATE Threads::Threads)
    add_test(NAME frame-lighting-workers COMMAND doom-frame-worker-tests)
    target_compile_features(doom-baked-lighting-tests PRIVATE cxx_std_17)
    add_test(NAME baked-lighting-rays COMMAND doom-baked-lighting-tests)
    if(APPLE)
        enable_language(CXX)
        add_executable(doom-surface-lighting-tests tests/surface_lighting.cpp)
        target_compile_features(doom-surface-lighting-tests PRIVATE cxx_std_17)
        add_test(NAME surface-lighting-transitions COMMAND doom-surface-lighting-tests)
        add_executable(doom-weapon-lighting-tests tests/weapon_lighting.cpp)
        target_compile_features(doom-weapon-lighting-tests PRIVATE cxx_std_17)
        add_test(NAME weapon-delighting COMMAND doom-weapon-lighting-tests)
        add_executable(doom-sprite-eyes-tests tests/sprite_eyes.cpp)
        target_compile_features(doom-sprite-eyes-tests PRIVATE cxx_std_17)
        add_test(NAME sprite-eye-detection COMMAND doom-sprite-eyes-tests)
    endif()
    add_executable(doom-screen-glass-tests tests/screen_glass.c)
    if(UNIX AND NOT APPLE)
        target_link_libraries(doom-screen-glass-tests PRIVATE m)
    endif()
    add_test(NAME screen-glass-detection COMMAND doom-screen-glass-tests)
    add_executable(doom-acoustic-glass-tests tests/acoustic_glass.c
        platform/audio/acoustic_graph.c platform/audio/occlusion.c)
    target_include_directories(doom-acoustic-glass-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/linuxdoom-1.10")
    target_link_libraries(doom-acoustic-glass-tests PRIVATE doom_options)
    if(UNIX AND NOT APPLE)
        target_link_libraries(doom-acoustic-glass-tests PRIVATE m)
    endif()
    add_test(NAME acoustic-glass-break COMMAND doom-acoustic-glass-tests)
    add_executable(doom-glass-audio-tests tests/glass_audio.c
        platform/audio/made_bank.c platform/audio/impact_synth.c platform/audio/spark_synth.c
        platform/audio/glass_synth.c platform/audio/fracture_synth.c platform/audio/step_synth.c
        platform/audio/flyby_synth.c platform/audio/gore_synth.c platform/audio/ambient_synth.c platform/audio/machine_synth.c
        platform/audio/liquid_synth.c platform/audio/fire_synth.c platform/audio/computer_synth.c platform/audio/hidden_synth.c)
    if(NOT WIN32)
        target_link_libraries(doom-glass-audio-tests PRIVATE m)
    endif()
    add_test(NAME glass-audio-synthesis COMMAND doom-glass-audio-tests)
    add_executable(doom-computer-audio-tests tests/computer_audio.c
        platform/audio/made_bank.c platform/audio/impact_synth.c platform/audio/spark_synth.c
        platform/audio/glass_synth.c platform/audio/fracture_synth.c platform/audio/step_synth.c
        platform/audio/flyby_synth.c platform/audio/gore_synth.c platform/audio/ambient_synth.c platform/audio/machine_synth.c
        platform/audio/liquid_synth.c platform/audio/fire_synth.c platform/audio/computer_synth.c platform/audio/hidden_synth.c
        platform/audio/ambience_voices.c platform/audio/resample.c)
    add_executable(doom-computer-presence-tests tests/computer_presence.c platform/audio/ambience.c)
    target_include_directories(doom-computer-presence-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/linuxdoom-1.10")
    target_link_libraries(doom-computer-presence-tests PRIVATE doom_options)
    if(NOT WIN32)
        target_link_libraries(doom-computer-audio-tests PRIVATE m)
        target_link_libraries(doom-computer-presence-tests PRIVATE m)
    endif()
    add_test(NAME computer-audio-synthesis COMMAND doom-computer-audio-tests)
    add_test(NAME computer-room-presence COMMAND doom-computer-presence-tests)
    add_executable(doom-wad-probe-tests tests/wad_probe.c platform/wad_probe.c)
    add_test(NAME wad-loader-probe COMMAND doom-wad-probe-tests)
    add_executable(doom-flyby-tests tests/flyby.c platform/audio/flyby.c)
    target_link_libraries(doom-flyby-tests PRIVATE doom_options)
    target_include_directories(doom-flyby-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/linuxdoom-1.10")
    if(UNIX)
        target_link_libraries(doom-flyby-tests PRIVATE m)
    endif()
    add_test(NAME near-miss-classification COMMAND doom-flyby-tests)
    add_executable(doom-portability-tests tests/portability.c)
    add_executable(doom-pk3-tests tests/pk3.c)
    target_link_libraries(doom-pk3-tests PRIVATE doom_headless_platform)
    add_test(NAME pk3-resources COMMAND doom-pk3-tests valid)
    foreach(case badwad script traversal png)
        add_test(NAME pk3-reject-${case} COMMAND doom-pk3-tests ${case})
        set_tests_properties(pk3-reject-${case} PROPERTIES WILL_FAIL TRUE)
    endforeach()
    target_link_libraries(doom-portability-tests PRIVATE doom_headless_platform)
    add_test(NAME portability COMMAND doom-portability-tests)
    add_test(NAME headless-help COMMAND doom-headless --help)
    add_test(NAME headless-requires-demo COMMAND doom-headless)
    if(DOOM_GLSLANG AND DOOM_SPIRV_CROSS)
        # Checks that platform/shaders compile; the committed header is not touched.
        add_test(NAME gpu-shaders-compile COMMAND ${CMAKE_COMMAND} -DGLSLANG=${DOOM_GLSLANG} -DSPIRV_CROSS=${DOOM_SPIRV_CROSS}
            -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/gpu_shaders_check.h -DWORK=${CMAKE_CURRENT_BINARY_DIR}/gpu-shaders
            -P ${CMAKE_CURRENT_SOURCE_DIR}/scripts/compile_gpu_shaders.cmake)
    endif()
    set_tests_properties(headless-requires-demo PROPERTIES WILL_FAIL TRUE)
endif()
