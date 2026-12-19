/* Alundra: Spielmenue (F10 / Strg+L / Select+L3) mit Mod- und Cheat-Schaltern.
 * Das Framework nutzt den recomp-ui-Provider bei Ein-Disc-Spielen nur als
 * "Standard" und haengt ihn dann nicht an. Hier wird er ausdruecklich
 * registriert, damit das Menue (inkl. Mods/Cheats-Zeilen) immer erscheint. */
#include "psx_menu_host.h"
#include "recomp_ui_psx_menu.h"

#if defined(__GNUC__) || defined(__clang__)
__attribute__((constructor))
static void alundra_register_menu(void) {
    psx_menu_set_provider(recomp_ui_psx_menu_provider());
}
#endif
