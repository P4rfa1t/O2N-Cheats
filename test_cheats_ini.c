#define _POSIX_C_SOURCE 200809L

#include "storage.h"
#include "lang.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef _WIN32
#include <direct.h>
#define make_directory(path) _mkdir(path)
#else
#define make_directory(path) mkdir(path, 0700)
#endif

#define INI(s) ((O2nCheatsIni){(s), sizeof(s) - 1})

static char other_game[] =
    "game = 第二个游戏\r\n"
    "magic = O2N_OTHER_V1\r\n"
    "[walk]\r\n"
    "name = 移动速度\r\n"
    "levels = 关闭 / 快 / 很快\r\n"
    "slot = 3\r\n"
    "level = 0\r\nslot_val = 0\r\n"
    "level = 1\r\nslot_val = 2\r\npatch = main+0x4 0x1 0x2\r\n"
    "level = 2\r\nslot_val = 0xffffffff\r\npatch = main+0x4 0x1 0x3\r\n"
    "[jump]\r\n"
    "name = 跳跃\r\n"
    "levels = 关闭 / 开启\r\n"
    "level = 1\r\npatch = main+0x8 0x1 0x3\r\n";

static const char persona_path[] = "examples/persona-3-reload/cheats.ini";

static void read_persona(O2nCheatProfile *profile)
{
    O2nCheatsIni ini;
    assert(o2n_cheats_read(persona_path, &ini) == O2N_CHEATS_OK);
    assert(o2n_cheats_parse(&ini, profile) == O2N_CHEATS_OK);
    free(ini.data);
}

static void test_profiles(void)
{
    O2nCheatProfile persona, other;
    read_persona(&persona);
    O2nCheatsIni ini = INI(other_game);
    assert(o2n_cheats_parse(&ini, &other) == O2N_CHEATS_OK);
    assert(strcmp(persona.name, other.name) != 0);
    assert(!strcmp(persona.magic, "O2NCHEAT_P3R_V1"));
    assert(persona.has_build_id && persona.startup && persona.count == 11);
    for (unsigned i = 0; i < persona.count; ++i) {
        const O2nCheatEntry *entry = &persona.entries[i];
        int multiplier = i == 2 || i == 5 || i == 6;
        int has_max = i == 5 || i == 6;
        unsigned expected_levels = has_max ? 5u : (multiplier ? 4u : 2u);
        assert(entry->slot == (int)i && entry->count == expected_levels);
        for (unsigned level = 0; level < entry->count; ++level) {
            uint32_t expected_val = (has_max && level == 4) ? (i == 5 ? 99999u : 9999999u)
                                  : (multiplier ? (1u << level) : level);
            assert(entry->levels[level].has_value);
            assert(entry->levels[level].slot_value == expected_val);
            assert((entry->levels[level].body != NULL) == (level != 0));
        }
    }
    assert(other.count == 2 && other.entries[0].slot == 3 && other.entries[1].slot < 0);
    assert(other.entries[0].levels[2].slot_value == UINT32_MAX);
    assert(!strcmp(other.entries[0].levels[2].body, "patch = main+0x4 0x1 0x3\n"));
    o2n_cheats_free_profile(&persona);
    o2n_cheats_free_profile(&other);

    const O2nCheatsIni invalid[] = {
        INI("game = A\nmagic = too-short!\n"),
        INI("game = A\nbuild_id = 12\n"),
        INI("game = \xff\n"),
        INI("game = A\0game = B\n"),
        INI("game = A\n[x]\nname = X\nlevels = off / off\n"),
        INI("game = A\n[x]\nname = X\nlevels = off / on\nslot = 64\n"),
        INI("game = A\n[x]\nname = X\nlevels = off / on\nlevel = 2\n"),
        INI("game = A\n[x]\nname = X\nlevels = off / on\nlevel = 0\npatch = main+4 1 2\n"),
        INI("game = A\n[x]\nname = X\nlevels = off / on\nlevel = 1\ncode = cave+0xfffffffc 1 2\n"),
        INI("game = A\nmagic = O2N_ABCD\n[x]\nname = X\nlevels = off / on\nslot = 1\n"
            "level = 0\nslot_val = 0\nlevel = 1\nslot_val = 4294967296\n"),
        INI("game = A\nmagic = O2N_ABCD\n[x]\nname = X\nlevels = off / on\nslot = 1\n"
            "level = 0\nslot_val = 0\nlevel = 1\nslot_val = 0\n")
    };
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        assert(o2n_cheats_parse(&invalid[i], &other) == O2N_CHEATS_INVALID);
        assert(!other.count);
    }
    assert(o2n_cheats_parse(NULL, &other) == O2N_CHEATS_INVALID);
    assert(o2n_cheats_parse(&ini, NULL) == O2N_CHEATS_INVALID);
}

static void test_round_trip(void)
{
    O2nCheatProfile profile;
    read_persona(&profile);
    O2nCheatsIni original = INI("\xef\xbb\xbf" "# Existing\r\n"
                                "patch = main+0x124 0x12345678 0x87654321\r\n"
                                "code = cave+0x2a0 0x12345678\r\nstorage = keep");
    O2nCheatSelection selection = {0}, loaded;
    O2nCheatsIni current = original;
    for (unsigned char level = 0; level <= 3; ++level) {
        O2nCheatsIni next;
        for (unsigned slot = 0; slot < profile.count; ++slot) {
            selection[slot] = level % profile.entries[slot].count;
        }
        selection[6] = level;
        selection[7] = level != 0;
        assert(o2n_cheats_set_block(&profile, selection, &current, &next) == O2N_CHEATS_OK);
        assert(!memcmp(next.data, "\xef\xbb\xbf" "# BEGIN O2N-CHEATS\n", 22));
        assert(strstr(next.data, original.data + 3));
        assert(strstr(next.data, "# O2N-CHEATS startup\npatch = main+0x4b4 0xd10783ff 0x1558e0d3"));
        assert(strstr(next.data, "patch = main+0x5638800 0x00000000 "));
        assert(strstr(next.data, "patch = main+0x5638890 0x00000000 0xd10783ff"));
        assert(strstr(next.data, "patch = main+0x5638894 0x00000000 0x16a71f09"));
        assert(strstr(next.data, "patch = main+0x56388b0 0x00000000 0x79400811"));
        assert(strstr(next.data, "patch = main+0x563893c 0x00000000 0x79400810"));
        assert(strstr(next.data, "patch = main+0x5638968 0x00000000 0x79400810"));
        assert(strstr(next.data, "patch = main+0xc6dff8 0x94046ded "));
        assert((strstr(next.data, "# O2N-CHEATS entry money-protection\n") != NULL) == (level != 0));
        assert((strstr(next.data, "patch = main+0x5638fd8 ") != NULL) == (level != 0));
        assert(!strstr(next.data, "b:cave+") && !strstr(next.data, "code = cave+0x1000"));
        assert(o2n_cheats_load_block(&profile, &next, loaded) == O2N_CHEATS_OK);
        assert(!memcmp(selection, loaded, sizeof(loaded)));
        if (level) {
            free(current.data);
        }
        current = next;
    }
    O2nCheatsIni clean;
    assert(o2n_cheats_set_block(&profile, NULL, &current, &clean) == O2N_CHEATS_OK);
    assert(clean.size == original.size && !memcmp(clean.data, original.data, original.size));
    free(current.data);
    free(clean.data);
    o2n_cheats_free_profile(&profile);

    O2nCheatsIni definition = INI(other_game);
    assert(o2n_cheats_parse(&definition, &profile) == O2N_CHEATS_OK);
    memset(selection, 0, sizeof(selection));
    selection[0] = 2;
    selection[1] = 1;
    assert(o2n_cheats_set_block(&profile, selection, &original, &current) == O2N_CHEATS_OK);
    assert(o2n_cheats_load_block(&profile, &current, loaded) == O2N_CHEATS_OK);
    assert(!memcmp(selection, loaded, sizeof(loaded)));
    free(current.data);
    O2nCheatsIni legacy = INI("# BEGIN O2N-CHEATS\r\n"
                              "patch = main+0x4 0x1 0x3\r\n"
                              "patch = main+0x8 0x1 0x3\r\n# END O2N-CHEATS");
    assert(o2n_cheats_load_block(&profile, &legacy, loaded) == O2N_CHEATS_OK);
    assert(!memcmp(selection, loaded, sizeof(loaded)));
    o2n_cheats_free_profile(&profile);
}

static void test_blocks_and_conflicts(void)
{
    O2nCheatsIni ini = INI("before\r\n  # BEGIN O2N-CHEATS\r\n"
                           "patch = main+0x4 0x1 0x2\r\n# END O2N-CHEATS\r\nafter");
    O2nCheatsIni out;
    assert(o2n_cheats_edit(&ini, "", &out) == O2N_CHEATS_OK);
    assert(!strcmp(out.data, "before\r\nafter"));
    free(out.data);

    const O2nCheatsIni invalid[] = {
        INI("# END O2N-CHEATS\n"),
        INI("# BEGIN O2N-CHEATS\n"),
        INI("# BEGIN O2N-CHEATS\n# BEGIN O2N-CHEATS\n# END O2N-CHEATS\n"),
        INI("# BEGIN O2N-CHEATS\n# END O2N-CHEATS\n# END O2N-CHEATS\n"),
        INI("# BEGIN O2N-CHEATS\nname = keep me\n# END O2N-CHEATS\n"),
        INI("name = before\0name = after")
    };
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        assert(o2n_cheats_edit(&invalid[i], "", &out) == O2N_CHEATS_INVALID && !out.data);
    }
    ini = INI("# BEGIN O2N-CHEATS notes\nname = preserve\n");
    assert(o2n_cheats_edit(&ini, "", &out) == O2N_CHEATS_OK);
    assert(!strcmp(ini.data, out.data));
    free(out.data);
    assert(o2n_cheats_edit(&ini, "name = unrelated\n", &out) == O2N_CHEATS_INVALID);
    assert(o2n_cheats_edit(&ini, "patch = main+0x4 1 2", &out) == O2N_CHEATS_INVALID);
    assert(o2n_cheats_edit(NULL, "", &out) == O2N_CHEATS_INVALID);
    assert(o2n_cheats_edit(&ini, NULL, &out) == O2N_CHEATS_INVALID);

    O2nCheatProfile profile;
    read_persona(&profile);
    O2nCheatSelection selection = {1};
    ini = INI("patch = @other main+0x00e2bb04 0x1 0x2\n");
    assert(o2n_cheats_set_block(&profile, selection, &ini, &out) == O2N_CHEATS_CONFLICT);
    ini = INI("patch = main+0x5638800 0x0 0x1\n");
    assert(o2n_cheats_set_block(&profile, selection, &ini, &out) == O2N_CHEATS_CONFLICT);
    ini = INI("probe = main+0x5638fc0 0x2 name\n");
    assert(o2n_cheats_set_block(&profile, selection, &ini, &out) == O2N_CHEATS_CONFLICT);
    o2n_cheats_free_profile(&profile);
}

static void test_controls(void)
{
    O2nCheatProfile persona, other;
    read_persona(&persona);
    O2nCheatsIni ini = INI(other_game);
    assert(o2n_cheats_parse(&ini, &other) == O2N_CHEATS_OK);
    unsigned char region[80] = {0};
    unsigned char *block = region + 4;
    memcpy(block, persona.magic, O2N_CHEATS_MAGIC);
    memcpy(block + 16, "O2N1", 4);
    block[20] = 10;
    assert(!o2n_cheats_match_control(&persona, region, sizeof(region)));
    assert(!o2n_cheats_match_control(&persona, block, 23));
    assert(!o2n_cheats_match_control(&persona, block, 68));
    block[20] = 11;
    assert(!o2n_cheats_match_control(&persona, block, 67));
    assert(o2n_cheats_match_control(&persona, block, 68) == 68);
    assert(!o2n_cheats_match_control(&other, block, 68));
    assert(!o2n_cheats_match_control(&persona, NULL, 68));
    uint64_t address;
    assert(o2n_cheats_slot_address(&persona, 0, 0x1004, 28, &address) && address == 0x101c);
    assert(!o2n_cheats_slot_address(&persona, 0, 0x1005, 28, &address));
    assert(!o2n_cheats_slot_address(&persona, 0, UINT64_MAX - 7, 28, &address));
    assert(!o2n_cheats_slot_address(&persona, 10, 0x1004, 67, &address));
    assert(o2n_cheats_slot_address(&persona, 10, 0x1004, 68, &address) && address == 0x1044);
    memcpy(block, other.magic, O2N_CHEATS_MAGIC);
    block[20] = 1;
    assert(!o2n_cheats_match_control(&other, block, 40));
    block[20] = 4;
    assert(o2n_cheats_match_control(&other, block, 40) == 40);
    assert(o2n_cheats_slot_address(&other, 0, 0x1004, 40, &address) && address == 0x1028);
    assert(!o2n_cheats_slot_address(&other, 1, 0x1004, 40, &address));
    block[22] = 1;
    assert(!o2n_cheats_match_control(&other, block, 40));
    block[22] = 0;
    block[16] = 'X';
    assert(!o2n_cheats_match_control(&other, block, 40));
    o2n_cheats_free_profile(&persona);
    o2n_cheats_free_profile(&other);
}

static void write_file(const char *path, const char *data)
{
    FILE *file = fopen(path, "wb");
    assert(file && fputs(data, file) >= 0 && fclose(file) == 0);
}

static void test_patches(void)
{
    O2nCheatsIni source = INI("game = Test\npatch = main+0x4 0x1 0x2\n"
                              "[x]\nname = Jump\nlevels = Off / On\nlevel = 1\n"
                              "code = cave+0x0 0x1\npatch = main+0x8 0x1 b:cave+0x0\n");
    O2nCheatProfile profile;
    assert(o2n_cheats_parse(&source, &profile) == O2N_CHEATS_OK);
    unsigned char build[32] = {0xab};
    O2nCheatSelection selection = {1}, loaded;
    O2nCheatsIni game = INI("code = cave+0x0 0x2\n");
    const O2nCheatsIni *configs[] = {&game};
    O2nCheatsIni out;
    assert(o2n_cheats_format_patches(&profile, selection, build, configs, 1, &out) == O2N_CHEATS_OK);
    assert(!strcmp(out.data, "# BEGIN O2N-CHEATS\nmodule_id = main ab000000000000000000000000000000\n"
                             "# O2N-CHEATS startup\npatch = main+0x4 0x1 0x2\n"
                             "# O2N-CHEATS entry x\ncode = cave+0x0 0x1\npatch = main+0x8 0x1 b:cave+0x0\n"
                             "# END O2N-CHEATS\nend\n"));
    assert(o2n_cheats_load_patches(&profile, &out, loaded) == O2N_CHEATS_OK && loaded[0] == 1);
    O2nCheatsIni crlf = INI("\xef\xbb\xbf# BEGIN O2N-CHEATS\r\n"
                            "module_id = main ab000000000000000000000000000000\r\n"
                            "# O2N-CHEATS startup\r\npatch = main+0x4 0x1 0x2\r\n"
                            "# O2N-CHEATS entry x\r\ncode = cave+0x0 0x1\r\npatch = main+0x8 0x1 b:cave+0x0\r\n"
                            "# END O2N-CHEATS\r\nend");
    assert(o2n_cheats_load_patches(&profile, &crlf, loaded) == O2N_CHEATS_OK && loaded[0] == 1);
    crlf.size -= 3;
    assert(o2n_cheats_load_patches(&profile, &crlf, loaded) == O2N_CHEATS_CONFLICT);
    assert(o2n_cheats_last_detail()->kind == O2N_CHEATS_DETAIL_STALE_BLOCK);
    profile.has_build_id = 1;
    assert(o2n_cheats_load_patches(&profile, &out, loaded) == O2N_CHEATS_CONFLICT);
    profile.has_build_id = 0;
    free(out.data);

    game = INI("patch = main+0x8 0x1 0x2\n");
    assert(o2n_cheats_format_patches(&profile, selection, build, configs, 1, &out) == O2N_CHEATS_CONFLICT);
    assert(o2n_cheats_last_detail()->kind == O2N_CHEATS_DETAIL_ENTRY_CONFLICT);
    assert(!strcmp(o2n_cheats_last_detail()->entry, "Jump"));
    o2n_cheats_free_profile(&profile);

    source = INI("game = Test\npatch = main+0x8 0x1 0x2\n"
                 "[x]\nname = X\nlevels = Off / On\nlevel = 1\ncode = cave+0x0 0x1\ncode = cave+0x0 0x2\n");
    assert(o2n_cheats_parse(&source, &profile) == O2N_CHEATS_OK);
    assert(o2n_cheats_format_patches(&profile, selection, build, configs, 1, &out) == O2N_CHEATS_CONFLICT);
    assert(o2n_cheats_last_detail()->kind == O2N_CHEATS_DETAIL_STARTUP_CONFLICT);
    assert(o2n_cheats_format_patches(&profile, selection, build, NULL, 0, &out) == O2N_CHEATS_CONFLICT);
    assert(o2n_cheats_last_detail()->kind == O2N_CHEATS_DETAIL_ENTRY_CONFLICT);
    o2n_cheats_free_profile(&profile);
}

static void test_example_patches(void)
{
    const char *paths[] = {persona_path, "examples/fire-emblem-fortune-s-weave/cheats.ini",
                           "examples/donkey-kong-bananza/cheats.ini"};
    for (unsigned i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i) {
        O2nCheatsIni source, out;
        O2nCheatProfile profile;
        O2nCheatSelection selected = {0}, loaded;
        assert(o2n_cheats_read(paths[i], &source) == O2N_CHEATS_OK);
        assert(o2n_cheats_parse(&source, &profile) == O2N_CHEATS_OK);
        free(source.data);
        for (unsigned j = 0; j < profile.count; ++j) {
            selected[j] = (unsigned char)(profile.entries[j].count - 1);
        }
        assert(o2n_cheats_format_patches(&profile, selected, profile.build_id, NULL, 0, &out) ==
               O2N_CHEATS_OK);
        assert(o2n_cheats_load_patches(&profile, &out, loaded) == O2N_CHEATS_OK);
        assert(!memcmp(selected, loaded, sizeof(loaded)));
        free(out.data);
        o2n_cheats_free_profile(&profile);
    }
}

static void test_patch_limits(void)
{
    O2nCheatProfile profile = {0};
    O2nCheatSelection selection = {0};
    unsigned char build[32] = {0};
    build[31] = 0xff;
    O2nCheatsIni out;
    profile.startup = malloc(65536);
    assert(profile.startup);
    for (unsigned code = 0; code <= 1; ++code) {
        unsigned limit = code ? 128 : 512;
        char *tail = profile.startup;
        for (unsigned i = 0; i <= limit; i += code ? 2 : 1) {
            if (i == limit) {
                assert(o2n_cheats_format_patches(&profile, selection, build, NULL, 0, &out) == O2N_CHEATS_OK);
                assert(strstr(out.data, "00000000000000ff\n"));
                free(out.data);
            }
            if (code) {
                const char *line = i == limit ? "code = cave+0x%x b:main+0x0\n" :
                                                "code = cave+0x%x b:main+0x0 bl:main+0x4\n";
                tail += sprintf(tail, line, i * 4);
            } else {
                tail += sprintf(tail, "patch = main+0x%x 0x1 0x2\n", i * 4);
            }
        }
        assert(o2n_cheats_format_patches(&profile, selection, build, NULL, 0, &out) == O2N_CHEATS_INVALID);
    }
    /* Long notes exceed the byte limit before reaching 512 patches. */
    free(profile.startup);
    profile.startup = malloc(300000);
    assert(profile.startup);
    char *tail = profile.startup;
    for (unsigned i = 0; i < 300; ++i) {
        tail += sprintf(tail, "patch = main+0x%x 0x1 0x2 %0900u\n", i * 4, i);
    }
    assert(o2n_cheats_format_patches(&profile, selection, build, NULL, 0, &out) == O2N_CHEATS_INVALID);
    strcpy(profile.startup, "code = cave+0x3ffc 0x1 0x2\n");
    assert(o2n_cheats_format_patches(&profile, selection, build, NULL, 0, &out) == O2N_CHEATS_INVALID);
    o2n_cheats_free_profile(&profile);
}

static void test_storage(void)
{
    char root[] = ".build/card-XXXXXX";
    assert(mkdtemp(root));
    const char *const dirs[] = {
        "games", "games/alpha", "games/beta", "games/beta/exefs", "games/empty", "cheats",
        "games/beta/updates", "games/beta/updates/10", "games/beta/updates/20",
        "games/beta/updates/30"
    };
    char path[256];
    for (size_t i = 0; i < sizeof(dirs) / sizeof(dirs[0]); ++i) {
        snprintf(path, sizeof(path), "%s/%s", root, dirs[i]);
        assert(make_directory(path) == 0);
    }
    const char *const paths[] = {
        "games/alpha/cheats.ini", "cheats/beta.ini", "cheats/alpha.ini",
        "games/beta/game.ini", "games/beta/updates/10/game.ini", "games/beta/updates/20/game.ini"
    };
    const char *const originals[] = {
        "game = Alpha\n[x]\nname = X\nlevels = off / on\nlevel = 1\ncode = cave+0x4 0x9\n",
        other_game, "game = Invalid fallback\n", "# base\r\nmemory = real",
        "# low update\nmemory = real\n", "# high update\npatch = main+8 1 2\n"
    };
    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i) {
        snprintf(path, sizeof(path), "%s/%s", root, paths[i]);
        write_file(path, originals[i]);
    }
    O2nCheatCatalog catalog;
    assert(o2n_cheats_discover(root, &catalog) == O2N_CHEATS_OK && catalog.count == 2 && !catalog.skipped);
    assert(catalog.games[0].count == 1 && catalog.games[1].count == 2);
    assert(!catalog.games[0].has_live && catalog.games[1].has_live);
    assert(!strcmp(catalog.games[0].name, "Alpha") && !strcmp(catalog.games[1].folder, "beta"));
    snprintf(path, sizeof(path), "%s/games/empty/cheats.ini", root);
    write_file(path, "game = Broken\n");
    assert(o2n_cheats_discover(root, &catalog) == O2N_CHEATS_OK && catalog.count == 2 &&
           catalog.skipped == 1 && catalog.skipped_listed == 1 &&
           !strcmp(catalog.skipped_folders[0], "empty"));
    assert(remove(path) == 0);
    O2nCheatProfile profile;
    assert(o2n_cheats_open(root, "../escape", &profile) == O2N_CHEATS_INVALID);
    assert(o2n_cheats_open(root, "alpha", &profile) == O2N_CHEATS_OK);
    O2nCheatSelection empty;
    int migrated;
    assert(o2n_cheats_load_sd(root, "alpha", &profile, empty, &migrated) == O2N_CHEATS_OK);
    assert(!migrated && !empty[0]);
    o2n_cheats_free_profile(&profile);
    assert(o2n_cheats_open(root, "beta", &profile) == O2N_CHEATS_OK);
    /* Synthetic profile without build_id exercises automatic NSO Build ID extraction. */
    assert(!profile.has_build_id);
    O2nCheatSelection selection = {1, 1}, loaded;
    int recovery, different;
    assert(o2n_cheats_load_sd(root, "beta", &profile, loaded, &different) == O2N_CHEATS_OK);
    assert(!loaded[0] && !loaded[1] && !different);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_IO);
    char patches[256], backup[300];
    snprintf(patches, sizeof(patches), "%s/games/beta/patches.ini", root);
    snprintf(backup, sizeof(backup), "%s.o2n-cheats.bak", patches);
    char nso_path[256];
    snprintf(nso_path, sizeof(nso_path), "%s/games/beta/exefs/main", root);
    unsigned char header[0x100] = {'N', 'S', 'O', '0'};
    header[0x40] = 0x11;
    FILE *nso = fopen(nso_path, "wb");
    assert(nso && fwrite(header, 1, sizeof(header), nso) == sizeof(header) && fclose(nso) == 0);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_CONFLICT);
    assert(o2n_cheats_last_detail()->kind == O2N_CHEATS_DETAIL_ENTRY_CONFLICT &&
           !strcmp(o2n_cheats_last_detail()->entry, "跳跃"));
    assert(!recovery);
    selection[1] = 0;
    snprintf(path, sizeof(path), "%s/games/beta/game.ini", root);
    struct stat before, after;
    assert(stat(path, &before) == 0);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_OK);
    assert(stat(path, &after) == 0);
    assert(before.st_ino == after.st_ino && before.st_mtime == after.st_mtime);
    O2nCheatsIni ini;
    assert(o2n_cheats_read(patches, &ini) == O2N_CHEATS_OK);
    assert(strstr(ini.data, "module_id = main 11000000000000000000000000000000\n"));
    free(ini.data);
    assert(rename(patches, backup) == 0);
    assert(o2n_cheats_load_sd(root, "beta", &profile, loaded, &different) == O2N_CHEATS_OK);
    assert(loaded[0] == 1 && !different && access(patches, F_OK) == 0);
    snprintf(path, sizeof(path), "%s/games/beta/updates/20/exefs", root);
    assert(make_directory(path) == 0);
    char update[256];
    snprintf(update, sizeof(update), "%s/games/beta/updates/20/exefs/main", root);
    write_file(update, "invalid");
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_INVALID);
    header[0x40] = 0xcd;
    nso = fopen(update, "wb");
    assert(nso && fwrite(header, 1, sizeof(header), nso) == sizeof(header) && fclose(nso) == 0);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_OK);
    assert(o2n_cheats_read(patches, &ini) == O2N_CHEATS_OK);
    assert(strstr(ini.data, "module_id = main cd000000000000000000000000000000\n"));
    free(ini.data);
    assert(remove(update) == 0 && rmdir(path) == 0);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_OK);
    profile.has_build_id = 1;
    profile.build_id[0] = 0x11;
    header[0x40] = 0x12;
    nso = fopen(nso_path, "wb");
    assert(nso && fwrite(header, 1, sizeof(header), nso) == sizeof(header) && fclose(nso) == 0);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_INVALID);
    profile.has_build_id = 0;
    selection[0] = 0;
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_OK);
    assert(access(patches, F_OK) != 0);
    selection[0] = 1;
    for (size_t i = 3; i < 5; ++i) {
        snprintf(path, sizeof(path), "%s/%s", root, paths[i]);
        O2nCheatsIni original = {(char *)originals[i], strlen(originals[i])};
        assert(o2n_cheats_set_block(&profile, selection, &original, &ini) == O2N_CHEATS_OK);
        write_file(path, ini.data);
        free(ini.data);
    }
    assert(o2n_cheats_load_sd(root, "beta", &profile, loaded, &different) == O2N_CHEATS_OK);
    assert(loaded[0] == 1 && different);
    assert(o2n_cheats_save_sd(root, "beta", &profile, loaded, &recovery) == O2N_CHEATS_OK);
    assert(o2n_cheats_load_sd(root, "beta", &profile, loaded, &different) == O2N_CHEATS_OK);
    assert(!different && loaded[0] == 1);
    for (size_t i = 3; i < 6; ++i) {
        snprintf(path, sizeof(path), "%s/%s", root, paths[i]);
        assert(o2n_cheats_read(path, &ini) == O2N_CHEATS_OK && !strcmp(ini.data, originals[i]));
        free(ini.data);
    }
    write_file(path, "# BEGIN O2N-CHEATS\npatch = main+0x4 0x1 0x3\n# END O2N-CHEATS\n");
    assert(o2n_cheats_load_sd(root, "beta", &profile, loaded, &different) == O2N_CHEATS_OK);
    assert(loaded[0] == 1 && different);
    write_file(patches, "end\n");
    assert(o2n_cheats_load_sd(root, "beta", &profile, loaded, &different) == O2N_CHEATS_CONFLICT);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_CONFLICT);
    assert(o2n_cheats_last_detail()->kind == O2N_CHEATS_DETAIL_STALE_BLOCK);
    write_file(backup, "old");
    assert(o2n_cheats_save_sd(root, "beta", &profile, NULL, &recovery) == O2N_CHEATS_OK);
    assert(access(patches, F_OK) != 0 && access(backup, F_OK) != 0);
    assert(o2n_cheats_read(path, &ini) == O2N_CHEATS_OK && !ini.size);
    free(ini.data);
    write_file(path, originals[5]);
    selection[0] = 0;
    assert(remove(nso_path) == 0);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_OK);
    assert(!recovery);
    o2n_cheats_free_profile(&profile);

    read_persona(&profile);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_IO);
    memcpy(header + 0x40, profile.build_id, sizeof(profile.build_id));
    nso = fopen(nso_path, "wb");
    assert(nso && fwrite(header, 1, sizeof(header), nso) == sizeof(header) && fclose(nso) == 0);
    assert(o2n_cheats_save_sd(root, "beta", &profile, selection, &recovery) == O2N_CHEATS_OK);
    assert(o2n_cheats_read(patches, &ini) == O2N_CHEATS_OK);
    assert(strstr(ini.data, "# O2N-CHEATS startup"));
    assert(o2n_cheats_load_patches(&profile, &ini, loaded) == O2N_CHEATS_OK);
    assert(!memcmp(selection, loaded, sizeof(loaded)));
    free(ini.data);
    assert(remove(nso_path) == 0);
    assert(o2n_cheats_save_sd(root, "beta", &profile, NULL, &recovery) == O2N_CHEATS_OK);
    assert(!recovery && access(patches, F_OK) != 0);
    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i) {
        O2nCheatsIni ini;
        snprintf(path, sizeof(path), "%s/%s", root, paths[i]);
        assert(o2n_cheats_read(path, &ini) == O2N_CHEATS_OK && !strcmp(ini.data, originals[i]));
        free(ini.data);
        assert(remove(path) == 0);
    }
    for (size_t i = sizeof(dirs) / sizeof(dirs[0]); i > 0; --i) {
        snprintf(path, sizeof(path), "%s/%s", root, dirs[i - 1]);
        assert(rmdir(path) == 0);
    }
    assert(rmdir(root) == 0);
    o2n_cheats_free_profile(&profile);
}

static void test_language(void)
{
    const char *paths[] = {persona_path, "examples/fire-emblem-fortune-s-weave/cheats.ini",
                           "examples/donkey-kong-bananza/cheats.ini"};
    const char *english[] = {"Party God Mode", "9,999,999 Gold", "Infinite Health"};
    const char *chinese[] = {"我方无敌", "金币 9,999,999", "锁血"};
    const unsigned counts[] = {11, 4, 23};
    O2nCheatProfile profile;
    assert(!strcmp(o2n_text(UI_Status), "Status"));
    assert(!strcmp(o2n_text(UI_Toggles), "O2NX-Cheats Live Toggles"));
    for (int zh = 0; zh <= 1; ++zh) {
        if (zh) {
            assert(o2n_lang_load("lang/O2NX-Cheats/zh-Hans.ini"));
            assert(!strcmp(o2n_text(UI_Toggles), "O2NX-Cheats 实时开关"));
#define O2N_STRING(key, english_text) assert(strcmp(o2n_text(UI_##key), english_text));
#include "strings.def"
#undef O2N_STRING
            assert(!strcmp(o2n_cheats_error_text(O2N_CHEATS_IO), "SD 卡读写失败"));
        }
        for (unsigned i = 0; i < 3; ++i) {
            O2nCheatsIni ini;
            assert(o2n_cheats_read(paths[i], &ini) == O2N_CHEATS_OK);
            assert(o2n_cheats_parse(&ini, &profile) == O2N_CHEATS_OK);
            assert(profile.count == counts[i]);
            assert(!strcmp(profile.entries[0].name, zh ? chinese[i] : english[i]));
            if (!i) {
                assert(!strcmp(profile.entries[2].levels[1].label, zh ? "2倍" : "2x"));
            }
            o2n_cheats_free_profile(&profile);
            free(ini.data);
        }
        O2nCheatsIni legacy = INI(other_game);
        assert(o2n_cheats_parse(&legacy, &profile) == O2N_CHEATS_OK);
        assert(!strcmp(profile.entries[0].name, "移动速度"));
        o2n_cheats_free_profile(&profile);
    }
    const char *partial = ".build/test-partial-lang.ini";
    FILE *file = fopen(partial, "wb");
    assert(file);
    assert(fputs("\xef\xbb\xbfStatus = 状态\r\nSave = \xff\nUnknownKey = ignored\n", file) >= 0);
    assert(!fclose(file));
    assert(o2n_lang_load(partial));
    assert(!strcmp(o2n_text(UI_Status), "状态"));
    assert(!strcmp(o2n_text(UI_Save), "Save Patches (+)"));
    assert(!strcmp(o2n_text(UI_Games), "Select Game"));
    assert(!remove(partial));
    assert(!o2n_lang_load(".build/no-such-language.ini"));
    assert(!strcmp(o2n_text(UI_Status), "Status"));
    O2nCheatsIni bad = INI("game = A\n[x]\nname = X\nlevels = Off / On\n"
                           "levels.zh-Hans = 关 / 开 / 最大\nlevel = 1\npatch = main+4 1 2\n");
    assert(o2n_cheats_parse(&bad, &profile) == O2N_CHEATS_INVALID);
}

static void test_bananza_round_trip(void)
{
    O2nCheatsIni ini, out;
    O2nCheatProfile profile;
    assert(o2n_cheats_read("examples/donkey-kong-bananza/cheats.ini", &ini) == O2N_CHEATS_OK);
    assert(o2n_cheats_parse(&ini, &profile) == O2N_CHEATS_OK);
    free(ini.data);
    assert(profile.count == 23 && profile.has_build_id);

    /* Ensure Bananza cheats do not collide with the Ounce2NX profile cave (0x120..0xb10). */
    O2nCheatsIni game_ini = INI("code = cave+0x700 0x5100056a 0x937d7d2c 0x71000d7f 0xfa50a988\n"
                                "code = cave+0x720 0xf900768d 0x14000006 0x3400008b 0xf100419f\n"
                                "code = cave+0xaf0 0xa94007e8 0x91428d08 0xf9456d08 0x910043e0\n");
    O2nCheatSelection selection = {0}, loaded;
    for (unsigned i = 0; i < profile.count; ++i) {
        selection[i] = (unsigned char)(profile.entries[i].count - 1);
    }
    assert(o2n_cheats_set_block(&profile, selection, &game_ini, &out) == O2N_CHEATS_OK);
    assert(o2n_cheats_load_block(&profile, &out, loaded) == O2N_CHEATS_OK);
    assert(!memcmp(loaded, selection, sizeof(selection)));
    O2nCheatsIni stale = INI("# BEGIN O2N-CHEATS\n# O2N-CHEATS entry unknown\n# END O2N-CHEATS\n");
    assert(o2n_cheats_load_block(&profile, &stale, loaded) == O2N_CHEATS_CONFLICT);
    assert(o2n_cheats_last_detail()->kind == O2N_CHEATS_DETAIL_STALE_BLOCK);
    free(out.data);
    assert(o2n_cheats_format_patches(&profile, selection, profile.build_id, NULL, 0, &out) == O2N_CHEATS_OK);
    assert(strstr(out.data, "module_id = main e25c90c1c136638885659fd55bf8a03b\n"));
    assert(o2n_cheats_load_patches(&profile, &out, loaded) == O2N_CHEATS_OK);
    assert(!memcmp(loaded, selection, sizeof(selection)));
    free(out.data);
    o2n_cheats_free_profile(&profile);
}

int main(void)
{
    test_language();
    test_profiles();
    test_round_trip();
    test_bananza_round_trip();
    test_blocks_and_conflicts();
    test_controls();
    test_patches();
    test_example_patches();
    test_patch_limits();
    test_storage();
    puts("test_cheats_ini: passed");
    return 0;
}
