#ifndef THEME_H
#define THEME_H

#include "types.h"

typedef struct {
    Color background;
    Color text;
    Color caret;
    Color ui_normal;
    Color ui_hovered;
    Color ui_active;
} Theme;

void theme_init_default(Theme *theme);
void theme_load(Theme *theme, const char *path);

#endif
