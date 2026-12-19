cmake_minimum_required(VERSION 3.20)
set(PSXRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/psxrecomp" CACHE PATH
    "Path to psxrecomp")
if(NOT EXISTS "${PSXRECOMP_ROOT}/runtime/runtime.cmake")
    message(FATAL_ERROR
        "PSXRecomp runtime is missing: ${PSXRECOMP_ROOT}/runtime/runtime.cmake\n"
        "This project expects the psxrecomp framework checkout at ${PSXRECOMP_ROOT}.\n"
        "Run: git submodule update --init --recursive\n"
        "If psxrecomp/ is not a submodule, set -DPSXRECOMP_ROOT=<path-to-psxrecomp>.")
endif()

project(Alundra LANGUAGES C CXX)

# --- Opt-in product surfaces (OFF by default in the framework) -------------
# Scaffold prompts / flags fill these. Without recomp-ui, PSX_RECOMP_UI is OFF.
# The wizard (WIZARD_CMAKE_BLOCK / ENABLE_SETUP_WIZARD) is the first-run disc
# picker; releases are compiled from the committed generated/ C, so it never
# needs to generate or rebuild anything on a player's machine.
# recomp-ui submodule present (PSX_RECOMP_UI defaults ON).
# Full netplay UI -- enable after adding recomp-ui + testing:
# if(EXISTS "${PSXRECOMP_ROOT}/lib/recomp-net/CMakeLists.txt")
#     set(PSX_NETPLAY ON CACHE BOOL "..." FORCE)
# endif()
# Lokaler Patch am Submodul recomp-ui: Mod-/Cheat-Zeilen im Spielmenue
# (patches/recomp-ui-menu-mods.patch). Wird beim Konfigurieren angewendet,
# falls er noch nicht drin ist.
find_package(Git QUIET)
set(_ALU_UI_PATCH "${CMAKE_CURRENT_SOURCE_DIR}/patches/recomp-ui-menu-mods.patch")
if(GIT_FOUND AND EXISTS "${_ALU_UI_PATCH}" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/recomp-ui/src")
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_CURRENT_SOURCE_DIR}/recomp-ui"
        apply --ignore-whitespace --check --reverse "${_ALU_UI_PATCH}"
        RESULT_VARIABLE _alu_ui_applied OUTPUT_QUIET ERROR_QUIET)
    if(NOT _alu_ui_applied EQUAL 0)
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_CURRENT_SOURCE_DIR}/recomp-ui"
            apply --ignore-whitespace "${_ALU_UI_PATCH}" RESULT_VARIABLE _alu_ui_rc)
        if(_alu_ui_rc EQUAL 0)
            message(STATUS "recomp-ui: Menue-Patch angewendet")
        else()
            message(WARNING "recomp-ui: Menue-Patch nicht anwendbar (Mod-/Cheat-Zeilen fehlen)")
        endif()
    endif()
endif()

set(PSX_SETUP_WIZARD ON CACHE BOOL
    "Advertise first-run setup wizard + Generate & rebuild in recomp-ui" FORCE)
include("${PSXRECOMP_ROOT}/runtime/runtime.cmake")

# This project's own mod catalog. The FRAMEWORK stages it -- together with its
# builtin psx.* packages -- into <exe-dir>/mods/bundled, and refuses to
# configure if a catalog exists here but is not declared. Shared Internal
# Resolution is included even with a builtin allowlist, enabled at 4x on fresh
# profiles, with 1x..32x choices; do not supply a title-local copy of that id.
# Never copy the catalog by hand: five titles did, and framework 4cc04be3's rename of the staged
# directory broke all five silently (bead beads-eio.3.101).
set(PSX_PRELOADED_MODS "${CMAKE_CURRENT_SOURCE_DIR}/mods/preloaded")
if(NOT IS_DIRECTORY "${PSX_PRELOADED_MODS}")
    set(PSX_PRELOADED_MODS "NONE")
endif()

psxrecomp_add_game_runtime(psx-runtime
    PRELOADED_MODS_DIR "${PSX_PRELOADED_MODS}"
    # Public releases may not ship the generic loading accelerators.
    EXCLUDE_BUILTIN_MODS
        psx.enhancement.cd-speed
        psx.enhancement.fast-loading
    # ENABLE_NETPLAY_IF_PRESENT
    # NETPLAY_LOBBY_URL ws://netplay.retcomm.net:8765
    ENABLE_SETUP_WIZARD
    WINDOW_TITLE "Alundra"
    DEFAULT_GAME_CONFIG_PATH "game.toml"
    MAX_PLAYERS 1
    # LAUNCHER_BOXART "${CMAKE_CURRENT_SOURCE_DIR}/launcher_assets/img/boxart.tga"
    APP_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/alundra.ico"
    # Committed game C (psxrecomp_cli.py generate; git add generated). Release
    # CI configures with -DPSXRECOMP_REQUIRE_GAME_C=ON so a checkout without
    # it fails instead of building a setup host.
    GEN_MARKER "generated/SLUS_005.53_dispatch.c"
    GEN_FULL_GLOB "generated/SLUS_005.53_full_*.c"
    CODEGEN_SETUP_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/codegen_setup.c"
)

# Title-owned trusted plugin: selects the 16:9 display aspect.
target_sources(psx-runtime PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/mods/alundra_widescreen.c")
target_sources(psx-runtime PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/mods/alundra_hud.c")
target_sources(psx-runtime PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/mods/alundra_bgcolor.c")
target_sources(psx-runtime PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/mods/alundra_edgefade.c")
target_sources(psx-runtime PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/mods/alundra_camclamp.c")
target_sources(psx-runtime PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/mods/alundra_pillarbox.c")
target_sources(psx-runtime PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/mods/alundra_cheats.c")
target_sources(psx-runtime PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/mods/alundra_menu.c")
target_include_directories(psx-runtime PRIVATE "${PSXRECOMP_ROOT}/runtime/include")

# Stage runtime configs next to the exe for direct build/ launches. Only copy
# files that exist — never fail POST_BUILD when game_options.toml is absent.
foreach(_PSX_RUNTIME_CONFIG game.toml game_options.toml)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_PSX_RUNTIME_CONFIG}")
        add_custom_command(TARGET psx-runtime POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/${_PSX_RUNTIME_CONFIG}"
                "$<TARGET_FILE_DIR:psx-runtime>/${_PSX_RUNTIME_CONFIG}"
            COMMENT "Staging ${_PSX_RUNTIME_CONFIG}"
            VERBATIM)
    endif()
endforeach()
