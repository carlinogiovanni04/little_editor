// INIT Configuration Library
// Copyright (c) 2026 Giovanni Carlino. All rights reserved.
// Licensed under the MIT License.

#ifndef INIT_H
#define INIT_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#ifdef __cplusplus
extern "C" {
#endif

//
// BASE LAYER - TYPES & LIMITS
//

typedef int8_t    InitI8;
typedef int16_t   InitI16;
typedef int32_t   InitI32;
typedef int64_t   InitI64;

typedef uint8_t   InitU8;
typedef uint16_t  InitU16;
typedef uint32_t  InitU32;
typedef uint64_t  InitU64;

typedef float     InitF32;
typedef double    InitF64;

typedef int32_t   InitB32;

typedef size_t    InitUSize;
typedef uintptr_t InitUPtr;

#define INIT_TRUE  1
#define INIT_FALSE 0

#ifndef INIT_USIZE_MAX
#define INIT_USIZE_MAX ((InitUSize)-1)
#endif

#ifndef INIT_MAX_CONFIGS
#define INIT_MAX_CONFIGS (1024ULL * 1024ULL)
#endif

#ifndef INIT_MAX_STRING_LEN
#define INIT_MAX_STRING_LEN (64ULL * 1024ULL * 1024ULL)
#endif

#define INIT_HEADER_IMPLEMENTATION static inline
#define INIT_ALIGN_UP_POW2(val, align) (((val) + ((InitUSize)(align) - 1)) & ~((InitUSize)(align) - 1))
#define INIT_ARRAY_COUNT(arr) (sizeof(arr) / sizeof((arr)[0]))

#define INIT_KB(n) ((InitUSize)(n) * 1024ULL)
#define INIT_MB(n) ((InitUSize)(n) * 1024ULL * 1024ULL)
#define INIT_GB(n) ((InitUSize)(n) * 1024ULL * 1024ULL * 1024ULL)
#define INIT_TB(n) ((InitUSize)(n) * 1024ULL * 1024ULL * 1024ULL * 1024ULL)

#define INIT_ASSERT(cond)                                                     \
    do {                                                                      \
        if (!(cond)) {                                                        \
            fprintf(stderr, "[INIT] - ASSERTION FAILED at %s:%d\n",           \
                    __FILE__, __LINE__);                                      \
            fflush(stderr);                                                   \
            exit(0xFF);                                                       \
        }                                                                     \
    } while (0)

//
// BASE LAYER - MEMORY
//

INIT_HEADER_IMPLEMENTATION void *init_memory_alloc(InitUSize size) {
    return malloc(size);
}

INIT_HEADER_IMPLEMENTATION void init_memory_free(void *ptr) {
    free(ptr);
}

INIT_HEADER_IMPLEMENTATION void init_memory_zero(void *ptr, InitUSize size) {
    if (ptr && size > 0) {
        memset(ptr, 0, size);
    }
}

//
// BASE LAYER - ARENAS
//

#define INIT_ARENA_DEFAULT_ALIGN (2 * sizeof(void *))

typedef struct {
    InitU8  *memory;
    InitUPtr position;
    InitUPtr capacity;
} InitArena;

INIT_HEADER_IMPLEMENTATION InitArena *init_arena_create(InitU64 size) {
    if (size > (InitU64)(INIT_USIZE_MAX - sizeof(InitArena) - INIT_ARENA_DEFAULT_ALIGN)) {
        return NULL;
    }

    InitUSize payload_size = (InitUSize)size;
    InitUSize total_size   = sizeof(InitArena) + payload_size + INIT_ARENA_DEFAULT_ALIGN;

    InitArena *arena = (InitArena *)init_memory_alloc(total_size);
    if (!arena) {
        return NULL;
    }

    InitUPtr raw_start     = (InitUPtr)(arena + 1);
    InitUPtr aligned_start = INIT_ALIGN_UP_POW2(raw_start, INIT_ARENA_DEFAULT_ALIGN);
    InitUSize slack        = (InitUSize)(aligned_start - raw_start);

    arena->memory   = (InitU8 *)aligned_start;
    arena->position = 0;
    arena->capacity = (total_size - sizeof(InitArena) > slack)
                        ? (total_size - sizeof(InitArena) - slack)
                        : 0;

    init_memory_zero(arena->memory, arena->capacity);
    return arena;
}

INIT_HEADER_IMPLEMENTATION void init_arena_destroy(InitArena *arena) {
    if (!arena) {
        return;
    }
    arena->memory   = NULL;
    arena->capacity = 0;
    arena->position = 0;
    init_memory_free(arena);
}

INIT_HEADER_IMPLEMENTATION InitB32 init_arena_can_push_aligned(const InitArena *arena, InitUSize size, InitUSize align) {
    if (!arena || !arena->memory || size == 0 || align == 0 || (align & (align - 1)) != 0) {
        return INIT_FALSE;
    }
    InitUPtr aligned_pos = INIT_ALIGN_UP_POW2(arena->position, align);
    if (aligned_pos < arena->position || aligned_pos > arena->capacity) {
        return INIT_FALSE;
    }
    return (size <= arena->capacity - aligned_pos) ? INIT_TRUE : INIT_FALSE;
}

INIT_HEADER_IMPLEMENTATION void *init_arena_push_aligned(InitArena *arena, InitUSize size, InitUSize align) {
    INIT_ASSERT(size > 0);
    INIT_ASSERT(align > 0 && (align & (align - 1)) == 0);
    INIT_ASSERT(arena != NULL && arena->memory != NULL);

    InitUPtr aligned_pos = INIT_ALIGN_UP_POW2(arena->position, align);
    INIT_ASSERT(aligned_pos >= arena->position && aligned_pos <= arena->capacity);
    INIT_ASSERT(size <= arena->capacity - aligned_pos);

    void *result = arena->memory + aligned_pos;
    arena->position = aligned_pos + size;
    return result;
}

INIT_HEADER_IMPLEMENTATION void *init_arena_push(InitArena *arena, InitUSize size) {
    return init_arena_push_aligned(arena, size, INIT_ARENA_DEFAULT_ALIGN);
}

INIT_HEADER_IMPLEMENTATION void init_arena_pop(InitArena *arena, InitUSize size) {
    INIT_ASSERT(arena != NULL);
    INIT_ASSERT(size <= arena->position);
    arena->position -= size;
}

INIT_HEADER_IMPLEMENTATION void init_arena_pop_to(InitArena *arena, InitUPtr pos) {
    INIT_ASSERT(arena != NULL);
    INIT_ASSERT(pos <= arena->position);
    arena->position = pos;
}

INIT_HEADER_IMPLEMENTATION void init_arena_clear(InitArena *arena) {
    if (!arena) {
        return;
    }
    arena->position = 0;
}

INIT_HEADER_IMPLEMENTATION void init_arena_debug_print_info(const InitArena *arena) {
    INIT_ASSERT(arena != NULL && arena->memory != NULL);
    printf("--- Arena Info for arena %p ---\n", (const void *)arena);
    printf("POSITION = %" PRIu64 "\n", (InitU64)arena->position);
    printf("CAPACITY = %" PRIu64 "\n", (InitU64)arena->capacity);
    printf("-------------------------------\n");
}

//
// BASE LAYER - STRINGS
//

typedef struct {
    InitU8 *data;
    InitU64 length;
} InitString;

INIT_HEADER_IMPLEMENTATION InitU64 init_c_string_length(const char *data) {
    if (!data) {
        return 0;
    }
    InitU64 i = 0;
    while (data[i] != '\0') {
        ++i;
    }
    return i;
}

INIT_HEADER_IMPLEMENTATION InitString init_string_copy_cstr(InitArena *arena, const char *data) {
    InitString result = {0};
    if (!arena || !arena->memory || !data) {
        return result;
    }

    InitU64 length = init_c_string_length(data);
    if (length == 0) {
        return result;
    }

    InitU8 *buf = (InitU8 *)init_arena_push(arena, (InitUSize)length);
    memcpy(buf, data, (size_t)length);

    result.data   = buf;
    result.length = length;
    return result;
}

INIT_HEADER_IMPLEMENTATION InitString init_string_copy_slice(InitArena *arena, InitString src) {
    InitString result = {0};
    if (!arena || !arena->memory || src.length == 0 || !src.data) {
        return result;
    }

    InitU8 *buf = (InitU8 *)init_arena_push(arena, (InitUSize)src.length);
    memcpy(buf, src.data, (size_t)src.length);

    result.data   = buf;
    result.length = src.length;
    return result;
}

INIT_HEADER_IMPLEMENTATION char *init_string_to_cstr_copy(InitArena *arena, InitString src) {
    if (!arena || !arena->memory) {
        return NULL;
    }
    InitUSize cap = (src.length < (InitU64)(INIT_USIZE_MAX - 1)) ? (InitUSize)src.length + 1 : 0;
    if (cap == 0) {
        return NULL;
    }
    char *out = (char *)init_arena_push(arena, cap);
    if (src.length > 0 && src.data) {
        memcpy(out, src.data, (size_t)src.length);
    }
    out[src.length] = '\0';
    return out;
}

INIT_HEADER_IMPLEMENTATION InitB32 init_string_equals_cstr(InitString a, const char *b) {
    if (!b) {
        return (a.length == 0) ? INIT_TRUE : INIT_FALSE;
    }
    InitU64 blen = init_c_string_length(b);
    if (a.length != blen) {
        return INIT_FALSE;
    }
    if (a.length == 0) {
        return INIT_TRUE;
    }
    return (a.data && memcmp(a.data, b, (size_t)a.length) == 0) ? INIT_TRUE : INIT_FALSE;
}

//
// ENDIAN & CHECKSUM HELPERS (LITTLE-ENDIAN WIRE FORMAT)
//

INIT_HEADER_IMPLEMENTATION void init_write_u32_le(InitU8 out[4], InitU32 v) {
    out[0] = (InitU8)(v & 0xFFu);
    out[1] = (InitU8)((v >> 8) & 0xFFu);
    out[2] = (InitU8)((v >> 16) & 0xFFu);
    out[3] = (InitU8)((v >> 24) & 0xFFu);
}

INIT_HEADER_IMPLEMENTATION InitU32 init_read_u32_le(const InitU8 in[4]) {
    return ((InitU32)in[0]) |
           ((InitU32)in[1] << 8) |
           ((InitU32)in[2] << 16) |
           ((InitU32)in[3] << 24);
}

INIT_HEADER_IMPLEMENTATION void init_write_u64_le(InitU8 out[8], InitU64 v) {
    for (int i = 0; i < 8; ++i) {
        out[i] = (InitU8)((v >> (i * 8)) & 0xFFu);
    }
}

INIT_HEADER_IMPLEMENTATION InitU64 init_read_u64_le(const InitU8 in[8]) {
    InitU64 v = 0;
    for (int i = 0; i < 8; ++i) {
        v |= ((InitU64)in[i]) << (i * 8);
    }
    return v;
}

INIT_HEADER_IMPLEMENTATION InitU32 init_crc32_update(InitU32 crc, const InitU8 *data, InitUSize len) {
    InitU32 c = crc ^ 0xFFFFFFFFu;
    for (InitUSize i = 0; i < len; ++i) {
        c ^= data[i];
        for (int b = 0; b < 8; ++b) {
            InitU32 mask = (InitU32)-(InitI32)(c & 1u);
            c = (c >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return c ^ 0xFFFFFFFFu;
}

//
// FILE FORMAT
//

typedef struct {
    InitU32 magic;       // 'INIT' -> 0x54494E49u
    InitU32 version;     // 1
    InitU64 num_configs;
} InitHeader;

typedef struct {
    InitString key;
    InitString value;
} InitConfig;

typedef struct {
    InitHeader  header;
    InitConfig *configs;
} InitFile;

typedef enum {
    INIT_IO_OK = 0,
    INIT_IO_ERR_ARGS,
    INIT_IO_ERR_OPEN,
    INIT_IO_ERR_SEEK,
    INIT_IO_ERR_IO,
    INIT_IO_ERR_TRUNCATED,
    INIT_IO_ERR_TRAILING_DATA,
    INIT_IO_ERR_MAGIC,
    INIT_IO_ERR_VERSION,
    INIT_IO_ERR_LIMIT,
    INIT_IO_ERR_CHECKSUM,
    INIT_IO_ERR_ARENA_CAPACITY
} InitIOStatus;
    
INIT_HEADER_IMPLEMENTATION InitHeader init_internal_header_create(InitU64 num_configs) {
    InitHeader header = {0};
    header.magic       = 0x54494E49u;
    header.version     = 1u;
    header.num_configs = num_configs;
    return header;
}

INIT_HEADER_IMPLEMENTATION void init_header_print(const InitHeader *header) {
    printf("[ HEADER START ]\n");
    if (!header) {
        printf("  (null)\n");
        printf("[ HEADER END ]\n");
        return;
    }

    InitU8 bytes[4] = {
        (InitU8)(header->magic & 0xFFu),
        (InitU8)((header->magic >> 8) & 0xFFu),
        (InitU8)((header->magic >> 16) & 0xFFu),
        (InitU8)((header->magic >> 24) & 0xFFu),
    };

    printf("  magic:       %.4s (0x%08X)\n", (const char *)bytes, header->magic);
    printf("  version:     %u\n", header->version);
    printf("  num_configs: %" PRIu64 "\n", header->num_configs);
    printf("[ HEADER END ]\n");
}

INIT_HEADER_IMPLEMENTATION InitConfig init_config_create(InitArena *arena, const char *key, const char *value) {
    InitConfig cfg = {0};
    cfg.key   = init_string_copy_cstr(arena, key);
    cfg.value = init_string_copy_cstr(arena, value);
    return cfg;
}

INIT_HEADER_IMPLEMENTATION InitFile init_file_create(InitArena *arena, const InitConfig *configs, InitU64 num_configs) {
    InitFile file = {0};
    file.header = init_internal_header_create(num_configs);

    if (num_configs == 0) {
        return file;
    }

    INIT_ASSERT(arena != NULL && arena->memory != NULL);
    INIT_ASSERT(configs != NULL);
    INIT_ASSERT(num_configs <= (InitU64)(INIT_USIZE_MAX / sizeof(InitConfig)));

    file.configs = (InitConfig *)init_arena_push(arena, (InitUSize)(num_configs * sizeof(InitConfig)));

    for (InitU64 i = 0; i < num_configs; ++i) {
        file.configs[i].key   = init_string_copy_slice(arena, configs[i].key);
        file.configs[i].value = init_string_copy_slice(arena, configs[i].value);
    }

    return file;
}

INIT_HEADER_IMPLEMENTATION InitB32 init_file_find_value(const InitFile *file, const char *key, InitString *out_value) {
    if (!file || !file->configs || !key) {
        return INIT_FALSE;
    }
    for (InitU64 i = 0; i < file->header.num_configs; ++i) {
        if (init_string_equals_cstr(file->configs[i].key, key)) {
            if (out_value) {
                *out_value = file->configs[i].value;
            }
            return INIT_TRUE;
        }
    }
    return INIT_FALSE;
}

INIT_HEADER_IMPLEMENTATION InitIOStatus init_internal_write_u32_le(FILE *out, InitU32 v, InitU32 *crc) {
    InitU8 buf[4];
    init_write_u32_le(buf, v);
    if (fwrite(buf, 1, 4, out) != 4) {
        return INIT_IO_ERR_IO;
    }
    if (crc) {
        *crc = init_crc32_update(*crc, buf, 4);
    }
    return INIT_IO_OK;
}

INIT_HEADER_IMPLEMENTATION InitIOStatus init_internal_write_u64_le(FILE *out, InitU64 v, InitU32 *crc) {
    InitU8 buf[8];
    init_write_u64_le(buf, v);
    if (fwrite(buf, 1, 8, out) != 8) {
        return INIT_IO_ERR_IO;
    }
    if (crc) {
        *crc = init_crc32_update(*crc, buf, 8);
    }
    return INIT_IO_OK;
}

INIT_HEADER_IMPLEMENTATION InitIOStatus init_file_write_to_disk(const char *file_path, const InitFile *file) {
    if (!file_path || !file) {
        return INIT_IO_ERR_ARGS;
    }
    FILE *out = NULL;
    
#ifdef _WIN32
    fopen_s(&out, file_path, "wb");
#else
    out = fopen(file_path, "wb");
#endif
    if (!out) {
        return INIT_IO_ERR_OPEN;
    }

    InitU32 crc = 0;
    InitIOStatus status = INIT_IO_OK;

    status = init_internal_write_u32_le(out, 0x54494E49u, &crc);
    if (status != INIT_IO_OK) goto fail;

    status = init_internal_write_u32_le(out, 1u, &crc);
    if (status != INIT_IO_OK) goto fail;

    status = init_internal_write_u64_le(out, file->header.num_configs, &crc);
    if (status != INIT_IO_OK) goto fail;

    for (InitU64 i = 0; i < file->header.num_configs; ++i) {
        const InitConfig *cfg = &file->configs[i];

        status = init_internal_write_u64_le(out, cfg->key.length, &crc);
        if (status != INIT_IO_OK) goto fail;
        if (cfg->key.length > 0) {
            if (!cfg->key.data || fwrite(cfg->key.data, 1, (size_t)cfg->key.length, out) != (size_t)cfg->key.length) {
                status = INIT_IO_ERR_IO;
                goto fail;
            }
            crc = init_crc32_update(crc, cfg->key.data, (InitUSize)cfg->key.length);
        }

        status = init_internal_write_u64_le(out, cfg->value.length, &crc);
        if (status != INIT_IO_OK) goto fail;
        if (cfg->value.length > 0) {
            if (!cfg->value.data || fwrite(cfg->value.data, 1, (size_t)cfg->value.length, out) != (size_t)cfg->value.length) {
                status = INIT_IO_ERR_IO;
                goto fail;
            }
            crc = init_crc32_update(crc, cfg->value.data, (InitUSize)cfg->value.length);
        }
    }

    status = init_internal_write_u32_le(out, crc, NULL);
    if (status != INIT_IO_OK) goto fail;

    if (fflush(out) != 0 || fclose(out) != 0) {
        return INIT_IO_ERR_IO;
    }
    return INIT_IO_OK;

fail:
    fclose(out);
    return status;
}

INIT_HEADER_IMPLEMENTATION InitB32 init_internal_read_exact(
    FILE *in,
    void *dst,
    InitUSize size,
    InitU64 *remaining,
    InitU32 *crc)
{
    if (size == 0) {
        return INIT_TRUE;
    }
    if (!remaining || *remaining < size) {
        return INIT_FALSE;
    }
    if (fread(dst, 1, size, in) != size) {
        return INIT_FALSE;
    }
    *remaining -= (InitU64)size;
    if (crc) {
        *crc = init_crc32_update(*crc, (const InitU8 *)dst, size);
    }
    return INIT_TRUE;
}

INIT_HEADER_IMPLEMENTATION InitFile init_file_read_from_disk(
    const char *file_path,
    InitArena *arena,
    InitIOStatus *out_status)
{
    InitFile file = {0};
    InitIOStatus status = INIT_IO_OK;
    FILE *in = NULL;
    InitUPtr saved_pos = (arena && arena->memory) ? arena->position : 0;

    if (!file_path || !arena || !arena->memory) {
        status = INIT_IO_ERR_ARGS;
        goto fail;
    }
#ifdef _WIN32
    // NOTE(Giovanni): I hate msvc
    fopen_s(&in, file_path, "rb");
#else
    in = fopen(file_path, "rb");
#endif
    if (!in) {
        status = INIT_IO_ERR_OPEN;
        goto fail;
    }
    if (fseek(in, 0, SEEK_END) != 0) {
        status = INIT_IO_ERR_SEEK;
        goto fail;
    }

    long file_size_signed = ftell(in);
    if (file_size_signed < 0 || fseek(in, 0, SEEK_SET) != 0) {
        status = INIT_IO_ERR_SEEK;
        goto fail;
    }

    InitU64 remaining = (InitU64)file_size_signed;
    if (remaining < 16u + 4u) { // header (16) + crc32 (4)
        status = INIT_IO_ERR_TRUNCATED;
        goto fail;
    }

    InitU8 u32_buf[4];
    InitU8 u64_buf[8];
    InitU32 crc = 0;

    if (!init_internal_read_exact(in, u32_buf, 4, &remaining, &crc)) {
        status = INIT_IO_ERR_TRUNCATED;
        goto fail;
    }
    file.header.magic = init_read_u32_le(u32_buf);

    if (!init_internal_read_exact(in, u32_buf, 4, &remaining, &crc)) {
        status = INIT_IO_ERR_TRUNCATED;
        goto fail;
    }
    file.header.version = init_read_u32_le(u32_buf);

    if (!init_internal_read_exact(in, u64_buf, 8, &remaining, &crc)) {
        status = INIT_IO_ERR_TRUNCATED;
        goto fail;
    }
    file.header.num_configs = init_read_u64_le(u64_buf);

    if (file.header.magic != 0x54494E49u) {
        status = INIT_IO_ERR_MAGIC;
        goto fail;
    }
    if (file.header.version != 1u) {
        status = INIT_IO_ERR_VERSION;
        goto fail;
    }
    if (file.header.num_configs > INIT_MAX_CONFIGS ||
        file.header.num_configs > (InitU64)(INIT_USIZE_MAX / sizeof(InitConfig))) {

        status = INIT_IO_ERR_LIMIT;
        goto fail;
    }

    if (remaining < 4u) {
        status = INIT_IO_ERR_TRUNCATED;
        goto fail;
    }
    InitU64 payload_and_crc = remaining;
    if (file.header.num_configs > (payload_and_crc - 4u) / 16u) {
        status = INIT_IO_ERR_TRUNCATED;
        goto fail;
    }

    if (file.header.num_configs > 0) {
        InitUSize configs_bytes = (InitUSize)(file.header.num_configs * sizeof(InitConfig));
        if (!init_arena_can_push_aligned(arena, configs_bytes, INIT_ARENA_DEFAULT_ALIGN)) {
            status = INIT_IO_ERR_ARENA_CAPACITY;
            goto fail;
        }
        file.configs = (InitConfig *)init_arena_push(arena, configs_bytes);
        for (InitU64 i = 0; i < file.header.num_configs; ++i) {
            if (!init_internal_read_exact(in, u64_buf, 8, &remaining, &crc)) {
                status = INIT_IO_ERR_TRUNCATED;
                goto fail;
            }
            InitU64 klen = init_read_u64_le(u64_buf);

            if (klen > INIT_MAX_STRING_LEN || klen > (InitU64)INIT_USIZE_MAX) {
                status = INIT_IO_ERR_LIMIT;
                goto fail;
            }
            if (remaining < 4u || klen > remaining - 4u) {
                status = INIT_IO_ERR_TRUNCATED;
                goto fail;
            }

            InitU8 *kdata = NULL;
            if (klen > 0) {
                if (!init_arena_can_push_aligned(arena, (InitUSize)klen, INIT_ARENA_DEFAULT_ALIGN)) {
                    status = INIT_IO_ERR_ARENA_CAPACITY;
                    goto fail;
                }
                kdata = (InitU8 *)init_arena_push(arena, (InitUSize)klen);
                if (!init_internal_read_exact(in, kdata, (InitUSize)klen, &remaining, &crc)) {
                    status = INIT_IO_ERR_TRUNCATED;
                    goto fail;
                }
            }

            if (!init_internal_read_exact(in, u64_buf, 8, &remaining, &crc)) {
                status = INIT_IO_ERR_TRUNCATED;
                goto fail;
            }
            InitU64 vlen = init_read_u64_le(u64_buf);

            if (vlen > INIT_MAX_STRING_LEN || vlen > (InitU64)INIT_USIZE_MAX) {
                status = INIT_IO_ERR_LIMIT;
                goto fail;
            }
            if (remaining < 4u || vlen > remaining - 4u) {
                status = INIT_IO_ERR_TRUNCATED;
                goto fail;
            }

            InitU8 *vdata = NULL;
            if (vlen > 0) {
                if (!init_arena_can_push_aligned(arena, (InitUSize)vlen, INIT_ARENA_DEFAULT_ALIGN)) {
                    status = INIT_IO_ERR_ARENA_CAPACITY;
                    goto fail;
                }
                vdata = (InitU8 *)init_arena_push(arena, (InitUSize)vlen);
                if (!init_internal_read_exact(in, vdata, (InitUSize)vlen, &remaining, &crc)) {
                    status = INIT_IO_ERR_TRUNCATED;
                    goto fail;
                }
            }

            file.configs[i].key.data     = kdata;
            file.configs[i].key.length   = klen;
            file.configs[i].value.data   = vdata;
            file.configs[i].value.length = vlen;
        }
    }

    if (remaining != 4u) {
        status = INIT_IO_ERR_TRAILING_DATA;
        goto fail;
    }

    InitU32 expected_crc = crc;
    if (!init_internal_read_exact(in, u32_buf, 4, &remaining, NULL)) {
        status = INIT_IO_ERR_TRUNCATED;
        goto fail;
    }
    InitU32 file_crc = init_read_u32_le(u32_buf);
    if (file_crc != expected_crc) {
        status = INIT_IO_ERR_CHECKSUM;
        goto fail;
    }

    fclose(in);
    if (out_status) {
        *out_status = INIT_IO_OK;
    }
    return file;

fail:
    if (in) {
        fclose(in);
    }
    if (arena && arena->memory) {
        arena->position = saved_pos;
    }
    init_memory_zero(&file, sizeof(file));
    if (out_status) {
        *out_status = status;
    }
    return file;
}

#ifdef __cplusplus
}
#endif

#endif // INIT_H
