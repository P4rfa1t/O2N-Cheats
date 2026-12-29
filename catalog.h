#pragma once

#include <stdint.h>
#include "cheats_ini.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    O2N_CHEATS_ENTRIES = 24,
    O2N_CHEATS_LEVELS = 8,
    O2N_CHEATS_NAME = 96,
    O2N_CHEATS_MAGIC = 16,
    O2N_CHEATS_SLOTS = 64,
    O2N_CHEATS_CONTROL_HEADER = 24
};

typedef struct {
    char label[O2N_CHEATS_NAME];
    char *body;
    uint32_t slot_value;
    int has_value;
} O2nCheatLevel;

typedef struct {
    char id[48], name[O2N_CHEATS_NAME];
    unsigned count;
    int slot;
    O2nCheatLevel levels[O2N_CHEATS_LEVELS];
} O2nCheatEntry;

typedef struct {
    char name[O2N_CHEATS_NAME];
    char magic[O2N_CHEATS_MAGIC];
    unsigned char build_id[32];
    int has_build_id;
    char *startup;
    unsigned count;
    O2nCheatEntry entries[O2N_CHEATS_ENTRIES];
} O2nCheatProfile;

typedef unsigned char O2nCheatSelection[O2N_CHEATS_ENTRIES];

typedef enum {
    O2N_CHEATS_DETAIL_NONE = 0,
    O2N_CHEATS_DETAIL_ENTRY_CONFLICT,
    O2N_CHEATS_DETAIL_STARTUP_CONFLICT,
    O2N_CHEATS_DETAIL_STALE_BLOCK
} O2nCheatsDetailKind;

typedef struct {
    O2nCheatsDetailKind kind;
    char entry[O2N_CHEATS_NAME];
} O2nCheatsDetail;

/* Parse into a fresh or released output. Other helpers take a parsed profile. */
O2nCheatsResult o2n_cheats_parse(const O2nCheatsIni *ini, O2nCheatProfile *profile);
void o2n_cheats_free_profile(O2nCheatProfile *profile);
O2nCheatsResult o2n_cheats_load_block(const O2nCheatProfile *profile, const O2nCheatsIni *ini,
                                     O2nCheatSelection selection);
/* A null selection removes the block, including any shared startup patches. */
O2nCheatsResult o2n_cheats_set_block(const O2nCheatProfile *profile, const O2nCheatSelection selection,
                                    const O2nCheatsIni *ini, O2nCheatsIni *out);
/* Pass the active NSO build ID and the existing game configurations. */
O2nCheatsResult o2n_cheats_format_patches(const O2nCheatProfile *profile,
                                        const O2nCheatSelection selection,
                                        const unsigned char build[32],
                                        const O2nCheatsIni *const configs[], unsigned count,
                                        O2nCheatsIni *out);
O2nCheatsResult o2n_cheats_load_patches(const O2nCheatProfile *profile, const O2nCheatsIni *ini,
                                      O2nCheatSelection selection);
const O2nCheatsDetail *o2n_cheats_last_detail(void);
void o2n_cheats_clear_detail(void);

/* Returns the size of the entire block, or zero for an incompatible header. */
size_t o2n_cheats_match_control(const O2nCheatProfile *profile, const void *data, size_t size);
int o2n_cheats_slot_address(const O2nCheatProfile *profile, unsigned entry,
                            uint64_t address, size_t size, uint64_t *slot_address);

#ifdef __cplusplus
}
#endif
