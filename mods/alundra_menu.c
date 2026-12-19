/* Alundra: Spielmenue (F10 / Strg+L / Select+L3) mit Mod- und Cheat-Schaltern.
 * Das Framework nutzt den recomp-ui-Provider bei Ein-Disc-Spielen nur als
 * "Standard" und haengt ihn dann nicht an. Hier wird er ausdruecklich
 * registriert, damit das Menue (inkl. Mods/Cheats-Zeilen) immer erscheint.
 *
 * Cheats sind bei jedem frischen Start AUS: vor dem Laden der Mod-Auswahl
 * (Konstruktor laeuft vor main) werden alle Features "cheat*" in
 * <exe-dir>/mods/state.toml auf enabled = false gesetzt. Ein Neustart aus dem
 * Menue (Schalter wirken erst nach dem Neustart) erbt die Umgebung und
 * ueberspringt das Zuruecksetzen, sonst liesse sich kein Cheat einschalten. */
#include "psx_menu_host.h"
#include "recomp_ui_psx_menu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <unistd.h>
#endif

#define ALU_SESSION_ENV "ALUNDRA_SESSION_STARTED"

static int alundra_exe_dir(char *dir, size_t cap) {
#if defined(_WIN32)
    DWORD n = GetModuleFileNameA(NULL, dir, (DWORD)cap);
    if (n == 0 || n >= cap) return 0;
#else
    ssize_t n = readlink("/proc/self/exe", dir, cap - 1);
    if (n <= 0) return 0;
    dir[n] = 0;
#endif
    char *slash = strrchr(dir, '/');
    char *back = strrchr(dir, '\\');
    if (back && (!slash || back > slash)) slash = back;
    if (!slash) return 0;
    *slash = 0;
    return 1;
}

static void alundra_reset_cheats(void) {
    char path[1024];
    if (!alundra_exe_dir(path, sizeof path - 32)) return;
    strcat(path, "/mods/state.toml");
    FILE *f = fopen(path, "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0 || size > (1 << 20)) { fclose(f); return; }
    char *text = (char *)malloc((size_t)size + 1);
    char *out = (char *)malloc((size_t)size + 64);
    if (!text || !out) { fclose(f); free(text); free(out); return; }
    size_t got = fread(text, 1, (size_t)size, f);
    fclose(f);
    text[got] = 0;

    size_t o = 0;
    int in_cheat = 0, changed = 0;
    for (char *line = text; *line;) {
        char *end = strchr(line, '\n');
        size_t len = end ? (size_t)(end - line) + 1 : strlen(line);
        if (!strncmp(line, "[[", 2)) in_cheat = 0;
        else if (!strncmp(line, "id = \"cheat", 11)) in_cheat = 1;
        if (in_cheat && !strncmp(line, "enabled = true", 14)) {
            const char *rep = "enabled = false";
            size_t rl = strlen(rep);
            memcpy(out + o, rep, rl);
            o += rl;
            /* keep the rest of the line (CR/LF) */
            memcpy(out + o, line + 14, len - 14);
            o += len - 14;
            changed = 1;
        } else {
            memcpy(out + o, line, len);
            o += len;
        }
        line += len;
    }
    if (changed) {
        f = fopen(path, "wb");
        if (f) { fwrite(out, 1, o, f); fclose(f); }
    }
    free(text);
    free(out);
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((constructor))
static void alundra_register_menu(void) {
    psx_menu_set_provider(recomp_ui_psx_menu_provider());
    if (!getenv(ALU_SESSION_ENV)) {
        alundra_reset_cheats();
#if defined(_WIN32)
        _putenv_s(ALU_SESSION_ENV, "1");
#else
        setenv(ALU_SESSION_ENV, "1", 1);
#endif
    }
}
#endif
