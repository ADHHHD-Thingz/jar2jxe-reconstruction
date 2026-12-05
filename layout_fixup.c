#include "jxe_rom.h"
#include <stdint.h>

/*
 * Build self-relative pointer tables and set section flags.
 * Reconstructed from FUN_10016a64.
 */
int layout_self_relative_pointers(
    uint32_t *rom_header,
    uint32_t *write_cursor,
    int has_methods,
    int has_fields,
    int has_extra_sections)
{
    uint32_t flags = 0;
    uint32_t count = 0;
    uint32_t *table;

    if (has_methods) {
        flags |= ROM_FLAG_METHODS;
        count++;
    }
    if (has_fields) {
        flags |= ROM_FLAG_FIELDS;
        count++;
    }
    if (has_extra_sections) {
        flags |= ROM_FLAG_EXTRA1 | ROM_FLAG_EXTRA2;
        count += 2;
    }

    if (count > 0) {
        flags &= ~0x2000U;
        table = write_cursor;
        rom_header[0x19] = (uint32_t)((intptr_t)table - (intptr_t)rom_header) - 0x64;
        (void)table;
    }

    rom_header[0x18] = flags;
    return JXE_SUCCESS;
}

uint32_t align_rom_size(uint32_t size) {
    return (size + 7U) & ~7U;
}
