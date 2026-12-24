#include "lang.h"
#include "ini_text.h"
#include <stdio.h>

static const struct {
    const char *key, *english;
} strings[] = {
#define O2N_STRING(key, english) {#key, english},
#include "strings.def"
#undef O2N_STRING
};

static char translations[UI_Count][128];
static int chinese;

const char *o2n_text(O2nString key)
{
    return chinese && translations[key][0] ? translations[key] : strings[key].english;
}

int o2n_lang_chinese(void)
{
    return chinese;
}

int o2n_lang_load(const char *path)
{
    chinese = 0;
    memset(translations, 0, sizeof(translations));
    FILE *file = path ? fopen(path, "rb") : NULL;
    if (!file) {
        return 0;
    }
    char line[256];
    int first = 1;
    while (fgets(line, sizeof(line), file)) {
        if (!strchr(line, '\n') && !feof(file)) {
            int ch;
            while ((ch = fgetc(file)) != EOF && ch != '\n') {}
            first = 0;
            continue;
        }
        char *key = line;
        if (first && !strncmp(key, "\xef\xbb\xbf", 3)) {
            key += 3;
        }
        first = 0;
        char *value = strchr(key, '=');
        if (!value) {
            continue;
        }
        *value++ = '\0';
        key = trim(key);
        for (int i = 0; i < UI_Count; ++i) {
            if (!strcmp(key, strings[i].key)) {
                if (label(translations[i], sizeof(translations[i]), trim(value))) {
                    chinese = 1;
                }
                break;
            }
        }
    }
    if (ferror(file)) {
        chinese = 0;
    }
    fclose(file);
    return chinese;
}
