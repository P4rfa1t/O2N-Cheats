#pragma once

#include "catalog.h"

#ifdef __cplusplus
extern "C" {
#endif

#define O2N_CHEATS_SD "sdmc:/switch/ounce2nx"
enum { O2N_CHEATS_GAMES = 128, O2N_CHEATS_FOLDER = 96, O2N_CHEATS_SKIPPED_MAX = 8 };

typedef struct {
    char folder[O2N_CHEATS_FOLDER];
    char name[O2N_CHEATS_NAME];
    unsigned count;
    int has_live;
} O2nCheatGame;

typedef struct {
    O2nCheatGame games[O2N_CHEATS_GAMES];
    unsigned count, skipped;
    char skipped_folders[O2N_CHEATS_SKIPPED_MAX][O2N_CHEATS_FOLDER];
    unsigned skipped_listed;
} O2nCheatCatalog;

O2nCheatsResult o2n_cheats_discover(const char *root, O2nCheatCatalog *catalog);
O2nCheatsResult o2n_cheats_open(const char *root, const char *folder, O2nCheatProfile *profile);
O2nCheatsResult o2n_cheats_load_sd(const char *root, const char *folder, const O2nCheatProfile *profile,
                                  O2nCheatSelection selection, int *different);
/* A null selection explicitly removes patches.ini and legacy blocks. */
O2nCheatsResult o2n_cheats_save_sd(const char *root, const char *folder, const O2nCheatProfile *profile,
                                  const O2nCheatSelection selection, int *recovery_needed);
const char *o2n_cheats_error_text(O2nCheatsResult result);

#ifdef __cplusplus
}
#endif
