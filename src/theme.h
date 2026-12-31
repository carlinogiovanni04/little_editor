#ifndef THEME_H
#define THEME_H

#include "types.h"

typedef struct {
    Color background;
    Color text;
    Color caret;
} Theme;

void theme_init_default(Theme *theme);
void theme_load(Theme *theme, const char *path);

#endif
