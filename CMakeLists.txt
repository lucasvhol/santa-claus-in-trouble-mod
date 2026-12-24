cmake_minimum_required(VERSION 3.25)
cmake_policy(SET CMP0141 NEW)
project(scit_hd_enhanced VERSION 1.0.0 LANGUAGES CXX RC)

# The mod's version: the only place it is written down. A release tag must be "v" + this.
set(SCIT_VERSION "1.0.0-beta.8")
# The Definitive edition counts its own versions.
option(SCIT_DEFINITIVE "Build the Definitive edition" OFF)
if(SCIT_DEFINITIVE)
    set(SCIT_VERSION "0.2.0-beta.3")
endif()
# v69: ON builds Blizzard's own project: the first-person mod alone, with its own settings file and log.
option(SCIT_BLIZZARD "Build the first-person mod alone" OFF)
if(SCIT_BLIZZARD)   # it counts its own versions too
    set(SCIT_VERSION "0.1.0-beta.4")
endif()
set(SCIT_VERSION_NUMS "1,0,0,1")
set(SCIT_RC_PRODUCT "Santa Claus in Trouble: Rewrapped")
if(SCIT_DEFINITIVE)
    set(SCIT_VERSION_NUMS "0,2,0,3")
    set(SCIT_RC_PRODUCT "Double Trouble Deluxe")
elseif(SCIT_BLIZZARD)
    set(SCIT_VERSION_NUMS "0,1,0,4")
    set(SCIT_RC_PRODUCT "Santa Claus in Trouble: Blizzard")
endif()

set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "scit-hd-enhanced native proxy MUST be built as 32-bit x86 (Win32). Current pointer size: ${CMAKE_SIZEOF_VOID_P}")
endif()

add_compile_definitions(
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
    SCIT_ENHANCED_VERSION="${SCIT_VERSION}"
)
if(SCIT_BLIZZARD)
    add_compile_definitions(SCIT_BLIZZARD_BUILD)
endif()
# The Definitive edition: Santa Claus in Trouble HD and Rosso Rabbit in one game, with looks and speed as the only settings.
if(SCIT_DEFINITIVE)
    add_compile_definitions(SCIT_DEFINITIVE_BUILD)
endif()
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/wd4127>)   # kDefinitive is a constant

if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/W4> $<$<COMPILE_LANGUAGE:CXX>:/permissive-> $<$<COMPILE_LANGUAGE:CXX>:/EHsc> $<$<COMPILE_LANGUAGE:CXX>:/utf-8> $<$<COMPILE_LANGUAGE:CXX>:/MP>)
    # v34: the programs name their debug file only, not the folder they were built in.
    add_link_options(/PDBALTPATH:%_PDB%)
    # Use static CRT (/MT) so the proxy DLL has zero external MSVC redistributable dependencies
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# v34: name, version and licence in a program's Properties.
function(scit_version_resource target name type desc)
    set(SCIT_RC_NAME ${name})
    set(SCIT_RC_TYPE ${type})
    set(SCIT_RC_DESC ${desc})
    set(SCIT_RC_FLAGS 0)
    if(SCIT_VERSION MATCHES "-")
        set(SCIT_RC_FLAGS VS_FF_PRERELEASE)
    endif()
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/native/resources/version.rc.in ${CMAKE_BINARY_DIR}/gen/${target}_version.rc @ONLY)
    target_sources(${target} PRIVATE ${CMAKE_BINARY_DIR}/gen/${target}_version.rc)
endfunction()

# Embedded Inika Bold: the typeface of the game's menus (SIL OFL 1.1, third_party/inika/OFL.txt).
set(SCIT_GEN_DIR ${CMAKE_BINARY_DIR}/gen)
function(scit_embed_binary src var out)
    file(READ ${src} hex HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," arr "${hex}")
    file(WRITE ${out} "// generated from third_party (see CMakeLists.txt)\n#pragma once\nalignas(4) static const unsigned char ${var}[] = {${arr}};\n")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${src})
endfunction()
scit_embed_binary(${CMAKE_CURRENT_SOURCE_DIR}/third_party/inika/Inika-Bold.ttf kInikaBold ${SCIT_GEN_DIR}/inika_bold.h)
# The mod's title in the main menu and the two pictures of Settings > Graphics (DXT5).
scit_embed_binary(${CMAKE_CURRENT_SOURCE_DIR}/native/resources/pictures/title.dds kPictureTitle ${SCIT_GEN_DIR}/picture_title.h)
scit_embed_binary(${CMAKE_CURRENT_SOURCE_DIR}/native/resources/pictures/graphics_original.dds kPictureOriginal ${SCIT_GEN_DIR}/picture_original.h)
scit_embed_binary(${CMAKE_CURRENT_SOURCE_DIR}/native/resources/pictures/graphics_rewrapped.dds kPictureRewrapped ${SCIT_GEN_DIR}/picture_rewrapped.h)
scit_embed_binary(${CMAKE_CURRENT_SOURCE_DIR}/native/resources/pictures/title_blizzard.dds kPictureBlizzard ${SCIT_GEN_DIR}/picture_blizzard.h)

# v9 Random chapter: level files, walk graph, generator, mesh reader, occlusion baker (no game access).
add_library(scit_random STATIC
    native/random/level.cpp
    native/random/levelwalk.cpp
    native/random/levelgen.cpp
    native/random/pak_index.cpp
    native/random/mesh.cpp
    native/random/bake.cpp
    native/random/relight.cpp
    native/random/tiles.cpp
    native/random/hard_themes.cpp
    native/random/blueprint.cpp
    native/random/own_pieces.cpp
)
target_include_directories(scit_random PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/native)

# The importer: the older games' own files made ready for the HD game, on the player's PC (nothing of theirs is shipped).
add_library(scit_importer STATIC
    native/importer/old_formats.cpp
    native/importer/texture.cpp
    native/importer/model.cpp
    native/importer/own_models.cpp
    native/importer/own_toys.cpp
    native/importer/heroes.cpp
    native/importer/fur.cpp
    native/importer/bake_level.cpp
    native/importer/rosso.cpp
    native/importer/looks.cpp
    native/importer/extras.cpp
    native/importer/all.cpp
    native/anim/anim_data.cpp
)
target_link_libraries(scit_importer PUBLIC scit_random ole32 windowscodecs)
add_executable(scit_import tools/import.cpp)
target_link_libraries(scit_import PRIVATE scit_importer)
if(SCIT_DEFINITIVE)
    set_target_properties(scit_import PROPERTIES OUTPUT_NAME "definitive-import")
else()
    target_link_libraries(scit_import PRIVATE ole32 shell32)
    set_target_properties(scit_import PROPERTIES OUTPUT_NAME "scit-rosso")
endif()
add_executable(scit_level_view tools/level_view.cpp)
target_link_libraries(scit_level_view PRIVATE scit_random)

# v13: the Rust co-op core (crates/coop), a 32-bit static library with the static CRT (.cargo/config.toml).
find_program(CARGO cargo REQUIRED)
set(SCIT_RUST_TARGET i686-pc-windows-msvc)
set(SCIT_COOP_LIB ${CMAKE_CURRENT_SOURCE_DIR}/target/${SCIT_RUST_TARGET}/release/scit_coop.lib)
file(GLOB SCIT_COOP_SRC CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/crates/coop/src/*.rs)
add_custom_command(
    OUTPUT ${SCIT_COOP_LIB}
    COMMAND ${CARGO} build -p scit-coop --lib --release --target ${SCIT_RUST_TARGET}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    DEPENDS ${SCIT_COOP_SRC} ${CMAKE_CURRENT_SOURCE_DIR}/crates/coop/Cargo.toml ${CMAKE_CURRENT_SOURCE_DIR}/.cargo/config.toml
    COMMENT "Building the Rust co-op core (scit-coop, ${SCIT_RUST_TARGET})"
    VERBATIM)
add_custom_target(scit_coop_build DEPENDS ${SCIT_COOP_LIB})
add_library(scit_coop STATIC IMPORTED GLOBAL)
set_target_properties(scit_coop PROPERTIES
    IMPORTED_LOCATION ${SCIT_COOP_LIB}
    # what `--print native-static-libs` reports for the Rust standard library
    INTERFACE_LINK_LIBRARIES "ntdll;userenv;ws2_32;dbghelp;synchronization")
add_dependencies(scit_coop scit_coop_build)

# Core shared library (static) for unit testing and proxy inclusion
add_library(scit_core STATIC
    native/shooter/baked.cpp
    native/shooter/original_art.cpp
    native/core/version_detect.cpp
    native/core/aob_scanner.cpp
    native/core/config.cpp
    native/core/leaderboard_guard.cpp
    native/core/score_guard.cpp
    native/core/plugin_main.cpp
    native/hooks/x86_disasm_min.cpp
    native/hooks/hook_manager.cpp
    native/diagnostics/logger.cpp
    native/display/display_manager.cpp
    native/performance/frame_limiter.cpp
    native/performance/hitches.cpp
    native/performance/watchdog.cpp
    native/gameplay/strafe.cpp
    native/rendering/shader_ahead.cpp
    native/rendering/render_manager.cpp
    native/audio/audio_config.cpp
    native/audio/music_player.cpp
    native/audio/old_sounds.cpp
    native/overlay/game_skin.cpp
    native/overlay/game_font.cpp
    native/overlay/hud_art.cpp
    native/core/presets.cpp
    native/core/play_styles.cpp
    native/core/choices.cpp
    native/gameplay/bells.cpp
    native/anim/anim_data.cpp
    native/anim/anim_player.cpp
    native/anim/santa_skin.cpp
    native/game/scene_ray.cpp
    native/input/input_manager.cpp
    native/input/controller_hooks.cpp
    native/gameplay/gameplay_qol.cpp
    native/gameplay/camera_control.cpp
    native/gameplay/first_person.cpp
    native/gameplay/moves.cpp
    native/gameplay/ride.cpp
    native/gameplay/moving.cpp
    native/gameplay/herd.cpp
    native/gameplay/ledge.cpp
    native/gameplay/modes.cpp
    native/gameplay/random_chapter.cpp
    native/gameplay/heroes.cpp
    native/gameplay/collectibles.cpp
    native/gameplay/looks.cpp
    native/rendering/hud_icons.cpp
    native/gameplay/ghost.cpp
    native/gameplay/coop.cpp
    native/net/steam_link.cpp
    native/net/local_link.cpp
    native/menu/menu_tour.cpp
    native/core/instance.cpp
    native/rendering/world_camera.cpp
    native/rendering/backdrop.cpp
    native/rendering/draw_reach.cpp
    native/rendering/partner_santa.cpp
    native/rendering/partner_hero.cpp
    native/rendering/foot_fit.cpp
    native/rendering/creature_skin.cpp
    native/gameplay/analog_move.cpp
    native/gameplay/travel.cpp
    native/gameplay/adventure.cpp
    native/gameplay/pit_rescue.cpp
    native/gameplay/lock_on.cpp
    native/gameplay/creature_ai.cpp
    native/gameplay/hazards.cpp
    native/gameplay/team.cpp
    native/gameplay/fun.cpp
    native/rendering/suit.cpp
    native/rendering/santa_preview.cpp
    native/rendering/portraits.cpp
    native/rendering/banners.cpp
    native/rendering/logos.cpp
    native/overlay/overlay_renderer.cpp
    native/overlay/clean_text.cpp
    native/overlay/garden_frame.cpp
    native/game/game_api.cpp
    native/menu/menu_files.cpp
    native/menu/native_menu.cpp
    native/shooter/view_mesh.cpp
    native/shooter/shooter.cpp
    native/shooter/attack_art.cpp
    native/shooter/attack_fx.cpp
    native/shooter/surface.cpp
    native/shooter/santa_arms.cpp
    native/shooter/paint.cpp
    native/shooter/viewmodel.cpp
    native/shooter/sfx.cpp
    native/night/night.cpp
)

find_program(SCIT_FXC fxc HINTS "$ENV{WindowsSdkVerBinPath}/x64" "$ENV{WindowsSdkVerBinPath}/x86")
if(SCIT_FXC)
    set(toy_ps "${CMAKE_CURRENT_BINARY_DIR}/gen/toy_ps.h")
    set(toy_vs "${CMAKE_CURRENT_BINARY_DIR}/gen/toy_vs.h")
    add_custom_command(OUTPUT "${toy_ps}" "${toy_vs}"
        COMMAND "${SCIT_FXC}" /nologo /T vs_3_0 /E vertex /D SCIT_VERTEX /Fh "${toy_vs}" /Vn toyVertexBytecode "${CMAKE_CURRENT_SOURCE_DIR}/native/shooter/toy.hlsl"
        COMMAND "${SCIT_FXC}" /nologo /T ps_3_0 /E main /Fh "${toy_ps}" /Vn toyBytecode "${CMAKE_CURRENT_SOURCE_DIR}/native/shooter/toy.hlsl"
        DEPENDS native/shooter/toy.hlsl VERBATIM)
    target_sources(scit_core PRIVATE "${toy_ps}" "${toy_vs}")
    target_include_directories(scit_core PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/gen")
    target_compile_definitions(scit_core PRIVATE SCIT_TOY_LIGHT)
    set(backdrop_ps "${CMAKE_CURRENT_BINARY_DIR}/gen/backdrop_ps.h")
    set(backdrop_vs "${CMAKE_CURRENT_BINARY_DIR}/gen/backdrop_vs.h")
    add_custom_command(OUTPUT "${backdrop_ps}" "${backdrop_vs}"
        COMMAND "${SCIT_FXC}" /nologo /T vs_3_0 /E vertex /D SCIT_VERTEX /Fh "${backdrop_vs}" /Vn backdropVertexBytecode "${CMAKE_CURRENT_SOURCE_DIR}/native/rendering/backdrop.hlsl"
        COMMAND "${SCIT_FXC}" /nologo /T ps_3_0 /E main /Fh "${backdrop_ps}" /Vn backdropPixelBytecode "${CMAKE_CURRENT_SOURCE_DIR}/native/rendering/backdrop.hlsl"
        DEPENDS native/rendering/backdrop.hlsl VERBATIM)
    target_sources(scit_core PRIVATE "${backdrop_ps}" "${backdrop_vs}")
    # v85: the bases under floating props and the mist's sheets
    set(scenery_vs "${CMAKE_CURRENT_BINARY_DIR}/gen/scenery_vs.h")
    set(scenery_solid "${CMAKE_CURRENT_BINARY_DIR}/gen/scenery_solid_ps.h")
    set(scenery_mist "${CMAKE_CURRENT_BINARY_DIR}/gen/scenery_mist_ps.h")
    set(scenery_ground "${CMAKE_CURRENT_BINARY_DIR}/gen/scenery_ground_ps.h")
    set(scenery_glow "${CMAKE_CURRENT_BINARY_DIR}/gen/scenery_glow_ps.h")
    add_custom_command(OUTPUT "${scenery_vs}" "${scenery_solid}" "${scenery_mist}" "${scenery_ground}" "${scenery_glow}"
        COMMAND "${SCIT_FXC}" /nologo /T vs_3_0 /E vertex /D SCIT_VERTEX /Fh "${scenery_vs}" /Vn sceneryVertexBytecode "${CMAKE_CURRENT_SOURCE_DIR}/native/rendering/scenery.hlsl"
        COMMAND "${SCIT_FXC}" /nologo /T ps_3_0 /E solid /Fh "${scenery_solid}" /Vn scenerySolidBytecode "${CMAKE_CURRENT_SOURCE_DIR}/native/rendering/scenery.hlsl"
        COMMAND "${SCIT_FXC}" /nologo /T ps_3_0 /E mist /Fh "${scenery_mist}" /Vn sceneryMistBytecode "${CMAKE_CURRENT_SOURCE_DIR}/native/rendering/scenery.hlsl"
        COMMAND "${SCIT_FXC}" /nologo /T ps_3_0 /E ground /Fh "${scenery_ground}" /Vn sceneryGroundBytecode "${CMAKE_CURRENT_SOURCE_DIR}/native/rendering/scenery.hlsl"
        COMMAND "${SCIT_FXC}" /nologo /T ps_3_0 /E glow /Fh "${scenery_glow}" /Vn sceneryGlowBytecode "${CMAKE_CURRENT_SOURCE_DIR}/native/rendering/scenery.hlsl"
        DEPENDS native/rendering/scenery.hlsl VERBATIM)
    target_sources(scit_core PRIVATE "${scenery_vs}" "${scenery_solid}" "${scenery_mist}" "${scenery_ground}" "${scenery_glow}")
    # The offline level viewer draws with the same programs.
    target_include_directories(scit_level_view PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/gen")
    target_link_libraries(scit_level_view PRIVATE user32)
    add_dependencies(scit_level_view scit_core)
    target_compile_definitions(scit_core PRIVATE SCIT_BACKDROP_SKY)
endif()
target_include_directories(scit_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/native
    ${SCIT_GEN_DIR}
)

target_link_libraries(scit_core PUBLIC
    scit_importer
    scit_random
    scit_coop
    windowscodecs
    ole32
    user32
    gdi32
    advapi32
    winmm
    shell32
    dxgi
    bcrypt
)

# x86 d3d9.dll proxy
# v100: the Original style's models and own surfaces, in every program that draws the weapons.
set(SCIT_ORIGINAL_WEAPONS native/resources/original_weapons.rc)
set_source_files_properties(${SCIT_ORIGINAL_WEAPONS} PROPERTIES OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/native/resources/original_weapons.bin")
add_executable(scit_bake_blizzard tools/bake_blizzard.cpp ${SCIT_ORIGINAL_WEAPONS})
target_link_libraries(scit_bake_blizzard PRIVATE scit_core)
set(blizzard_dir "${CMAKE_CURRENT_BINARY_DIR}/gen/blizzard")
file(MAKE_DIRECTORY "${blizzard_dir}")
add_custom_command(OUTPUT "${blizzard_dir}/blizzard.rc"
    COMMAND scit_bake_blizzard
    WORKING_DIRECTORY "${blizzard_dir}"
    DEPENDS scit_bake_blizzard VERBATIM)
add_library(scit_d3d9_proxy SHARED
    "${blizzard_dir}/blizzard.rc"
    ${SCIT_ORIGINAL_WEAPONS}
    native/proxy/d3d9_proxy.cpp
    native/proxy/d3d9_wrappers.cpp
    native/proxy/d3d9.def
)

set_target_properties(scit_d3d9_proxy PROPERTIES
    OUTPUT_NAME "d3d9"
    PREFIX ""
    SUFFIX ".dll"
)

target_link_libraries(scit_d3d9_proxy PRIVATE scit_core)
scit_version_resource(scit_d3d9_proxy d3d9.dll VFT_DLL "${SCIT_RC_PRODUCT} (mod for Santa Claus in Trouble HD)")

# v34: the installer's logic, tested with the rest; the program itself is at the end of this file.
add_library(scit_setup_core STATIC native/installer/setup_core.cpp native/installer/definitive_core.cpp)
target_link_libraries(scit_setup_core PUBLIC scit_core scit_importer version)

# Tests & synthetic harness
enable_testing()

add_executable(scit_native_tests
    tests/native_tests/test_main.cpp
    ${SCIT_ORIGINAL_WEAPONS}
)
target_link_libraries(scit_native_tests PRIVATE scit_core scit_setup_core)
target_compile_definitions(scit_native_tests PRIVATE SCIT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
# v49: in parts, so `ctest -j 6` runs them side by side; the program without arguments runs everything.
set(SCIT_SLOW_TESTS TestHome1 TestHome2 TestHome3 TestHome4 TestHome5 TestAdvent TestAdvent1 TestAdvent2 TestAdvent3 TestAdvent4 TestAdvent5 TestAdvent6 TestRandomV9)
add_test(NAME scit_native_tests COMMAND scit_native_tests --rest ${SCIT_SLOW_TESTS})
foreach(part ${SCIT_SLOW_TESTS})
    add_test(NAME scit_native_${part} COMMAND scit_native_tests ${part})
endforeach()
# v13: the co-op rules and the two-player network simulator, run as 32-bit like the proxy.
add_test(NAME rust_coop COMMAND ${CARGO} test -p scit-coop -p scit-coop-sim --target ${SCIT_RUST_TARGET}
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

# Developer check, not in ctest (needs the game's fmod.dll and the player's scit-music folder).
add_executable(render_music tools/render_music.cpp)   # for tools/make_music.py
add_executable(music_probe tests/music_probe/main.cpp)
target_link_libraries(music_probe PRIVATE scit_core)

add_executable(d3d9_harness WIN32
    tests/d3d9_harness/main.cpp
)
target_link_libraries(d3d9_harness PRIVATE scit_d3d9_proxy user32 gdi32)
add_test(NAME d3d9_harness_headless COMMAND d3d9_harness --headless)

# Offline Random chapter tool (never starts the game): generation checks, baker gate, previews.
add_executable(scit_level_tool tools/level_tool.cpp)
target_link_libraries(scit_level_tool PRIVATE scit_core)

# v18.1: Santa's generated clips, drawn on the real model.
add_executable(scit_anim_view tools/anim_view.cpp)
target_link_libraries(scit_anim_view PRIVATE scit_core)
add_executable(scit_fight_lab tools/fight_lab.cpp)
target_include_directories(scit_fight_lab PRIVATE native)   # headers only, so that it builds in seconds
add_executable(scit_creature_view tools/creature_view.cpp)
target_link_libraries(scit_creature_view PRIVATE scit_core)

# v54: the Blizzard mode's weapons as the player sees them.
add_executable(scit_shooter_view tools/shooter_view.cpp ${SCIT_ORIGINAL_WEAPONS})
target_link_libraries(scit_shooter_view PRIVATE scit_core)

# v9: builds level sets (v10: Hard chapters; Random off) in its own process, installed next to d3d9.dll as scit-levels.exe.
add_executable(scit_random_builder tools/random_builder.cpp)
target_link_libraries(scit_random_builder PRIVATE scit_random)
set_target_properties(scit_random_builder PROPERTIES OUTPUT_NAME "scit-levels")
scit_version_resource(scit_random_builder scit-levels.exe VFT_APP "Rewrapped: builds the extra chapters")

# v34: the installer, one program with d3d9.dll and scit-levels.exe inside.
file(GLOB SCIT_CAROLS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/carols/*.mid)   # tools/make_music.py
set(SCIT_SETUP_DLL ${CMAKE_BINARY_DIR}/d3d9.dll)
set(SCIT_SETUP_LEVELS ${CMAKE_BINARY_DIR}/scit-levels.exe)
set(SCIT_SETUP_ROSSO ${CMAKE_BINARY_DIR}/scit-rosso.exe)
if(NOT SCIT_DEFINITIVE)   # the platform mod's and Blizzard's; this edition has its own below
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/native/installer/setup.rc.in ${CMAKE_BINARY_DIR}/gen/setup.rc @ONLY)
add_executable(scit_setup WIN32 native/installer/setup_window.cpp ${CMAKE_BINARY_DIR}/gen/setup.rc)
set_source_files_properties(${CMAKE_BINARY_DIR}/gen/setup.rc PROPERTIES OBJECT_DEPENDS
    "${SCIT_SETUP_DLL};${SCIT_SETUP_LEVELS};${SCIT_SETUP_ROSSO};${CMAKE_CURRENT_SOURCE_DIR}/native/installer/setup.manifest;${SCIT_CAROLS}")
add_dependencies(scit_setup scit_d3d9_proxy scit_random_builder scit_import)
target_compile_definitions(scit_setup PRIVATE UNICODE _UNICODE)
target_link_libraries(scit_setup PRIVATE scit_setup_core comctl32 shell32 ole32)
target_link_options(scit_setup PRIVATE /MANIFEST:NO)
set_target_properties(scit_setup PROPERTIES OUTPUT_NAME "SCIT-HD-Enhanced-Setup")
scit_version_resource(scit_setup SCIT-HD-Enhanced-Setup.exe VFT_APP "Rewrapped Setup")
# v65: Blizzard's own installer: the same program and files, asking nothing about the platform mod.
add_executable(scit_setup_blizzard WIN32 native/installer/setup_window.cpp ${CMAKE_BINARY_DIR}/gen/setup.rc)
add_dependencies(scit_setup_blizzard scit_d3d9_proxy scit_random_builder scit_import)
target_compile_definitions(scit_setup_blizzard PRIVATE UNICODE _UNICODE SCIT_SETUP_BLIZZARD)
target_link_libraries(scit_setup_blizzard PRIVATE scit_setup_core comctl32 shell32 ole32)
target_link_options(scit_setup_blizzard PRIVATE /MANIFEST:NO)
set_target_properties(scit_setup_blizzard PROPERTIES OUTPUT_NAME "SCIT-Blizzard-Setup")
scit_version_resource(scit_setup_blizzard SCIT-Blizzard-Setup.exe VFT_APP "SCIT Blizzard Setup")
endif()

# The Definitive edition's installer: d3d9.dll and the importer in one program.
if(SCIT_DEFINITIVE)
    set(SCIT_SETUP_IMPORT ${CMAKE_BINARY_DIR}/definitive-import.exe)
    # The soundtracks' pieces for its levels, by the numbers they have in the other installer (carol_places.hpp ForTheOldGames).
    file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/native/installer/setup.rc.in SCIT_OLD_GAMES_LIST REGEX "assets/carols/[A-Za-z]+ (Menu|Results|Santa|Rosso|[0-9])")
    list(JOIN SCIT_OLD_GAMES_LIST "\n" SCIT_OLD_GAMES_CAROLS)
    string(CONFIGURE "${SCIT_OLD_GAMES_CAROLS}" SCIT_OLD_GAMES_CAROLS @ONLY)
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/native/installer/definitive.rc.in ${CMAKE_BINARY_DIR}/gen/definitive.rc @ONLY)
    add_executable(scit_setup_definitive WIN32 native/installer/definitive_window.cpp ${CMAKE_BINARY_DIR}/gen/definitive.rc)
    set_source_files_properties(${CMAKE_BINARY_DIR}/gen/definitive.rc PROPERTIES OBJECT_DEPENDS
        "${SCIT_SETUP_DLL};${SCIT_SETUP_IMPORT};${CMAKE_CURRENT_SOURCE_DIR}/native/installer/setup.manifest;${CMAKE_CURRENT_SOURCE_DIR}/LICENSE;${SCIT_CAROLS}")
    add_dependencies(scit_setup_definitive scit_d3d9_proxy scit_import)
    target_compile_definitions(scit_setup_definitive PRIVATE UNICODE _UNICODE)
    target_link_libraries(scit_setup_definitive PRIVATE scit_setup_core comctl32 shell32 ole32)
    target_link_options(scit_setup_definitive PRIVATE /MANIFEST:NO)
    set_target_properties(scit_setup_definitive PROPERTIES OUTPUT_NAME "Santa-Rosso-Definitive-Setup")
    scit_version_resource(scit_setup_definitive Santa-Rosso-Definitive-Setup.exe VFT_APP "Double Trouble Deluxe Setup")
endif()
