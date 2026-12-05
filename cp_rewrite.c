#include "jxe_rom.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/*
 * Complete self-relative encodings for every CP tag.
 * Based on FUN_10014264 switch and helpers FUN_10014864 / FUN_10014928 / FUN_10015e20.
 */

/* Emit raw 32-bit value (Integer/Float style) */
static void emit_raw_value(rom_cp_emitter_t *e, uint32_t index, uint32_t value, int code) {
    uint32_t *slot = e->cursor;
    slot[0] = value;
    slot[1] = 0;
    e->cursor += 2;
    if (e->used_map) e->used_map[index] = (uint8_t)code;
}

/* Emit long/double (two slots) */
static void emit_long_double(rom_cp_emitter_t *e, uint32_t index, uint32_t hi, uint32_t lo, int code) {
    uint32_t *slot = e->cursor;
    slot[0] = hi;
    slot[1] = lo;
    e->cursor += 2;
    if (e->used_map) e->used_map[index] = (uint8_t)code;
}

/* Emit Class or String with self-relative pointer to UTF-8 */
static void emit_class_or_string(rom_cp_emitter_t *e, uint32_t index, uint32_t utf_rom_offset, int is_string) {
    uint32_t *slot = e->cursor;
    int32_t rel = (int32_t)utf_rom_offset - (int32_t)((intptr_t)slot - (intptr_t)e->rom_base);
    slot[0] = (uint32_t)rel;
    slot[1] = is_string ? 1 : 2;
    e->cursor += 2;
    if (e->used_map) e->used_map[index] = is_string ? CP_STRING : CP_CLASS;
}

/* Emit Fieldref / Methodref / InterfaceMethodref with shared NAT */
static void emit_ref(rom_cp_emitter_t *e, uint32_t index, uint16_t class_idx,
                     uint32_t name_rom_off, uint32_t desc_rom_off) {
    uint32_t *slot = e->cursor;
    uint32_t *nat;

    slot[0] = class_idx;

    nat = e->cursor + 2;
    nat[0] = (uint32_t)((int32_t)name_rom_off - (int32_t)((intptr_t)nat - (intptr_t)e->rom_base));
    nat[1] = (uint32_t)((int32_t)desc_rom_off - 4 - (int32_t)((intptr_t)nat - (intptr_t)e->rom_base));

    slot[1] = (uint32_t)((intptr_t)nat - (intptr_t)slot) - 4;
    e->cursor = nat + 2;

    if (e->used_map) e->used_map[index] = CP_FIELDREF;
}

/* Emit NameAndType */
static void emit_name_and_type(rom_cp_emitter_t *e, uint32_t index,
                               uint32_t name_rom_off, uint32_t desc_rom_off) {
    uint32_t *slot = e->cursor;
    slot[0] = (uint32_t)((int32_t)name_rom_off - (int32_t)((intptr_t)slot - (intptr_t)e->rom_base));
    slot[1] = (uint32_t)((int32_t)desc_rom_off - 4 - (int32_t)((intptr_t)slot - (intptr_t)e->rom_base));
    e->cursor += 2;
    if (e->used_map) e->used_map[index] = CP_NAMEANDTYPE;
}

/* Public entry used by the pipeline */
int emit_cp_entry(rom_cp_emitter_t *e, uint8_t tag, uint32_t index,
                  uint32_t v1, uint32_t v2, uint16_t class_idx) {
    switch (tag) {
        case CP_INTEGER:
            emit_raw_value(e, index, v1, 0x0e);
            break;
        case CP_FLOAT:
            emit_raw_value(e, index, v1, 0x10);
            break;
        case CP_LONG:
            emit_long_double(e, index, v1, v2, 0x12);
            break;
        case CP_DOUBLE:
            emit_long_double(e, index, v1, v2, 0x06);
            break;
        case CP_CLASS:
            emit_class_or_string(e, index, v1, 0);
            break;
        case CP_STRING:
            emit_class_or_string(e, index, v1, 1);
            break;
        case CP_FIELDREF:
        case CP_METHODREF:
        case CP_INTERFACEMETHODREF:
            emit_ref(e, index, class_idx, v1, v2);
            break;
        case CP_NAMEANDTYPE:
            emit_name_and_type(e, index, v1, v2);
            break;
        case CP_UTF8:
            if (e->used_map) e->used_map[index] = CP_UTF8;
            break;
        default:
            return -1;
    }
    return 0;
}

/* Legacy wrappers kept for compatibility */
int emit_field_or_method_ref(uint32_t *rom_slot, uint16_t class_index,
                             int32_t name_offset, int32_t descriptor_offset,
                             uint32_t **write_cursor) {
    rom_cp_emitter_t e = { rom_slot, NULL, rom_slot, NULL };
    emit_ref(&e, 0, class_index, (uint32_t)name_offset, (uint32_t)descriptor_offset);
    *write_cursor = e.cursor;
    return 0;
}

int emit_rom_cp_slot(uint8_t **stream, int code, uint32_t index, int big_endian) {
    uint8_t *p = *stream;
    (void)code;
    if (big_endian) {
        p[0] = (uint8_t)((index >> 8) & 0xff);
        p[1] = (uint8_t)(index & 0xff);
    } else {
        p[0] = (uint8_t)(index & 0xff);
        p[1] = (uint8_t)((index >> 8) & 0xff);
    }
    *stream = p + 2;
    return 2;
}

void mark_cp_used(uint8_t *used_map, uint32_t index, uint8_t type_tag) {
    if (used_map && index < 65536) used_map[index] = type_tag;
}
