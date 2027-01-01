#include "theme.h"
#include "init.h"

static i32 hex_value(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static b32 parse_color(InitString value, Color *out)
{
    const char *s = (const char *)value.data;
    u64 len = value.length;

    if (!s || len == 0) return false;
    if (s[0] == '#') {
        s++;
        len--;
    }
    if (len != 6 && len != 8) return false;

    u8 parts[4] = {0, 0, 0, 255};
    u64 count = len / 2;
    for (u64 i = 0; i < count; ++i) {
        i32 hi = hex_value(s[i * 2]);
        i32 lo = hex_value(s[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        parts[i] = (u8)((hi << 4) | lo);
    }

    out->r = parts[0];
    out->g = parts[1];
    out->b = parts[2];
    out->a = parts[3];
    return true;
}

void theme_init_default(Theme *theme)
{
    if (!theme) return;
    theme->background = (Color){15, 19, 26, 255};   
    theme->text       = (Color){226, 232, 240, 255}; 
    theme->caret      = (Color){56, 189, 248, 255};  
    theme->ui_active   = (Color){30, 64, 96, 255};   // Pressed / selected fill
    theme->ui_hovered  = (Color){44, 56, 74, 255};   // Subtle hover elevation
    theme->ui_normal   = (Color){26, 33, 45, 255};   // Resting control surface
}

void theme_load(Theme *theme, const char *path)
{
    if (!theme) return;
    theme_init_default(theme);
    if (!path) return;

    InitArena *arena = init_arena_create(INIT_KB(64));
    if (!arena) return;

    InitIOStatus status = INIT_IO_OK;
    InitFile file = init_file_read_from_disk(path, arena, &status);
    if (status == INIT_IO_OK) {
        InitString value;
        if (init_file_find_value(&file, "background", &value)) parse_color(value, &theme->background);
        if (init_file_find_value(&file, "text", &value)) parse_color(value, &theme->text);
        if (init_file_find_value(&file, "caret", &value)) parse_color(value, &theme->caret);
        if (init_file_find_value(&file, "ui_active", &value)) parse_color(value, &theme->ui_active);
        if (init_file_find_value(&file, "ui_hovered", &value)) parse_color(value, &theme->ui_hovered);
        if (init_file_find_value(&file, "ui_normal", &value)) parse_color(value, &theme->ui_normal);



    }

    init_arena_destroy(arena);
}
