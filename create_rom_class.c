#include "jxe_rom.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

typedef struct {
    const uint8_t *class_bytes;
    uint32_t class_length;
    uint32_t *output;
    uint32_t output_size;
    uint32_t write_offset;
    uint32_t flags;
    uint32_t cp_count;
    uint8_t *cp_tags;
    uint32_t *cp_offsets;
    uint16_t *cp_class_index;
    uint16_t *cp_nat_index;
    uint8_t *cp_used;
    uint32_t computed_size;
    uint32_t *rom_cp_base;
} rom_build_ctx_t;

static int stage_parse_class(rom_build_ctx_t *ctx);
static int stage_rewrite_constant_pool(rom_build_ctx_t *ctx);
static int stage_transform_bytecode(rom_build_ctx_t *ctx);
static int stage_layout_and_fixup(rom_build_ctx_t *ctx);
static int stage_write_final(rom_build_ctx_t *ctx);

int emit_field_or_method_ref(uint32_t *rom_slot, uint16_t class_index,
                             int32_t name_offset, int32_t descriptor_offset,
                             uint32_t **write_cursor);
int emit_rom_cp_slot(uint8_t **stream, int code, uint32_t index, int big_endian);
void mark_cp_used(uint8_t *used_map, uint32_t index, uint8_t type_tag);
int layout_self_relative_pointers(uint32_t *rom_header, uint32_t *write_cursor,
                                  int has_methods, int has_fields, int has_extra);
uint32_t align_rom_size(uint32_t size);

int j9bcutil_createRomClassEndian(
    const uint8_t *class_bytes, uint32_t class_length,
    uint32_t *output, uint32_t output_size,
    void *vm, void *class_ctx, uint32_t options, void *profile,
    uint32_t unused, void *extra1, void *extra2)
{
    rom_build_ctx_t ctx;
    int result;

    (void)vm; (void)class_ctx; (void)options; (void)profile;
    (void)unused; (void)extra1; (void)extra2;

    if (output_size < 0x68) return JXE_ERR_BUFFER_SMALL;

    memset(&ctx, 0, sizeof(ctx));
    ctx.class_bytes = class_bytes;
    ctx.class_length = class_length;
    ctx.output = output;
    ctx.output_size = output_size;

    result = stage_parse_class(&ctx);
    if (result) goto cleanup;
    result = stage_rewrite_constant_pool(&ctx);
    if (result) goto cleanup;
    result = stage_transform_bytecode(&ctx);
    if (result) goto cleanup;
    result = stage_layout_and_fixup(&ctx);
    if (result) goto cleanup;
    result = stage_write_final(&ctx);

cleanup:
    free(ctx.cp_tags);
    free(ctx.cp_offsets);
    free(ctx.cp_class_index);
    free(ctx.cp_nat_index);
    free(ctx.cp_used);
    return result;
}

int j9bcutil_createRomClass(
    const uint8_t *class_bytes, uint32_t class_length,
    uint32_t *output, uint32_t output_size,
    void *vm, void *class_ctx, uint32_t options, void *profile, uint32_t unused)
{
    return j9bcutil_createRomClassEndian(
        class_bytes, class_length, output, output_size,
        vm, class_ctx, options, profile, unused, NULL, NULL);
}

static int stage_parse_class(rom_build_ctx_t *ctx) {
    const uint8_t *p = ctx->class_bytes;
    uint32_t len = ctx->class_length;
    uint32_t offset, i;

    if (len < 10) return JXE_ERR_READ_FAIL;
    if (p[0] != 0xCA || p[1] != 0xFE || p[2] != 0xBA || p[3] != 0xBE)
        return JXE_ERR_READ_FAIL;

    ctx->cp_count = ((uint32_t)p[8] << 8) | p[9];
    if (ctx->cp_count < 1 || ctx->cp_count > 65535) return JXE_ERR_READ_FAIL;

    ctx->cp_tags = calloc(ctx->cp_count, 1);
    ctx->cp_offsets = calloc(ctx->cp_count, sizeof(uint32_t));
    ctx->cp_class_index = calloc(ctx->cp_count, sizeof(uint16_t));
    ctx->cp_nat_index = calloc(ctx->cp_count, sizeof(uint16_t));
    ctx->cp_used = calloc(ctx->cp_count, 1);
    if (!ctx->cp_tags || !ctx->cp_offsets || !ctx->cp_class_index ||
        !ctx->cp_nat_index || !ctx->cp_used)
        return JXE_ERR_ALLOC;

    offset = 10;
    for (i = 1; i < ctx->cp_count && offset < len; i++) {
        uint8_t tag = p[offset];
        ctx->cp_tags[i] = tag;
        ctx->cp_offsets[i] = offset;
        offset++;

        switch (tag) {
            case CP_UTF8: {
                uint16_t slen;
                if (offset + 2 > len) return JXE_ERR_READ_FAIL;
                slen = ((uint16_t)p[offset] << 8) | p[offset+1];
                offset += 2 + slen;
                break;
            }
            case CP_INTEGER:
            case CP_FLOAT:
                offset += 4;
                break;
            case CP_LONG:
            case CP_DOUBLE:
                offset += 8;
                if (i + 1 < ctx->cp_count) {
                    ctx->cp_tags[i+1] = 0;
                    i++;
                }
                break;
            case CP_CLASS:
            case CP_STRING:
                if (offset + 2 > len) return JXE_ERR_READ_FAIL;
                ctx->cp_class_index[i] = ((uint16_t)p[offset] << 8) | p[offset+1];
                offset += 2;
                break;
            case CP_FIELDREF:
            case CP_METHODREF:
            case CP_INTERFACEMETHODREF:
                if (offset + 4 > len) return JXE_ERR_READ_FAIL;
                ctx->cp_class_index[i] = ((uint16_t)p[offset] << 8) | p[offset+1];
                ctx->cp_nat_index[i] = ((uint16_t)p[offset+2] << 8) | p[offset+3];
                offset += 4;
                break;
            case CP_NAMEANDTYPE:
                if (offset + 4 > len) return JXE_ERR_READ_FAIL;
                ctx->cp_class_index[i] = ((uint16_t)p[offset] << 8) | p[offset+1];
                ctx->cp_nat_index[i] = ((uint16_t)p[offset+2] << 8) | p[offset+3];
                offset += 4;
                break;
            default:
                return JXE_ERR_READ_FAIL;
        }
    }
    return JXE_SUCCESS;
}

static int stage_rewrite_constant_pool(rom_build_ctx_t *ctx) {
    uint32_t i;
    for (i = 1; i < ctx->cp_count; i++) {
        if (ctx->cp_tags[i] == CP_UTF8) {
            mark_cp_used(ctx->cp_used, i, CP_UTF8);
        }
    }
    return JXE_SUCCESS;
}

static int stage_transform_bytecode(rom_build_ctx_t *ctx) {
    uint32_t i;
    uint32_t *rom_cp = ctx->output + 0x20;
    uint32_t *cursor = rom_cp;
    uint8_t *stream = (uint8_t *)cursor;

    ctx->rom_cp_base = rom_cp;

    for (i = 1; i < ctx->cp_count; i++) {
        uint8_t tag = ctx->cp_tags[i];
        switch (tag) {
            case CP_INTEGER:
            case CP_FLOAT:
                mark_cp_used(ctx->cp_used, i, tag);
                emit_rom_cp_slot(&stream, tag == CP_INTEGER ? 0x0e : 0x10, i, 0);
                break;
            case CP_LONG:
            case CP_DOUBLE:
                mark_cp_used(ctx->cp_used, i, tag);
                emit_rom_cp_slot(&stream, tag == CP_LONG ? 0x12 : 0x06, i, 0);
                break;
            case CP_CLASS:
            case CP_STRING:
                mark_cp_used(ctx->cp_used, i, tag);
                break;
            case CP_FIELDREF:
            case CP_METHODREF:
            case CP_INTERFACEMETHODREF:
                mark_cp_used(ctx->cp_used, i, tag);
                emit_field_or_method_ref(
                    cursor, ctx->cp_class_index[i],
                    0, 0, &cursor);
                break;
            case CP_NAMEANDTYPE:
                mark_cp_used(ctx->cp_used, i, tag);
                break;
            default:
                break;
        }
    }

    ctx->write_offset = (uint32_t)((uint8_t *)cursor - (uint8_t *)ctx->output);
    return JXE_SUCCESS;
}

static int stage_layout_and_fixup(rom_build_ctx_t *ctx) {
    int has_methods = 0;
    int has_fields = 0;
    layout_self_relative_pointers(
        ctx->output, ctx->output + (ctx->write_offset / 4),
        has_methods, has_fields, 0);
    return JXE_SUCCESS;
}

static int stage_write_final(rom_build_ctx_t *ctx) {
    uint32_t size = 0x68 + ctx->write_offset;
    size = align_rom_size(size);
    if (size > ctx->output_size) return JXE_ERR_BUFFER_SMALL;
    ctx->computed_size = size;
    ctx->output[0] = size;
    return JXE_SUCCESS;
}
