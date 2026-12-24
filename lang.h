#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
#define O2N_STRING(key, english) UI_##key,
#include "strings.def"
#undef O2N_STRING
    UI_Count
} O2nString;

const char *o2n_text(O2nString key);
int o2n_lang_load(const char *path);
int o2n_lang_chinese(void);

#ifdef __cplusplus
}
#endif
