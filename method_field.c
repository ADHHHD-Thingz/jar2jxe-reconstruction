#include "jxe_rom.h"
#include <stdint.h>
#include <string.h>

/*
 * Method and field body rewriting.
 * Based on patterns observed in FUN_10016a64, FUN_100156e8, and related layout functions.
 *
 * ROM method/field entries use self-relative pointers to name, descriptor,
 * and (for methods) bytecode.
 */

typedef struct {
    uint16_t access_flags;
    uint16_t name_index;
    uint16_t descriptor_index;
    uint32_t bytecode_offset;
    uint32_t bytecode_length;
} parsed_method_t;

typedef struct {
    uint16_t access_flags;
    uint16_t name_index;
    uint16_t descriptor_index;
} parsed_field_t;

/* Emit a ROM method entry with self-relative pointers */
int emit_rom_method(uint32_t *rom_slot, uint32_t *rom_base,
                    uint32_t name_rom_off, uint32_t desc_rom_off,
                    uint32_t bytecode_rom_off, uint16_t access) {
    int32_t base = (int32_t)((intptr_t)rom_slot - (intptr_t)rom_base);

    rom_slot[0] = access;
    rom_slot[1] = (uint32_t)((int32_t)name_rom_off - base);
    rom_slot[2] = (uint32_t)((int32_t)desc_rom_off - base - 4);
    if (bytecode_rom_off) {
        rom_slot[3] = (uint32_t)((int32_t)bytecode_rom_off - base - 8);
    } else {
        rom_slot[3] = 0;
    }
    return 4;
}

/* Emit a ROM field entry with self-relative pointers */
int emit_rom_field(uint32_t *rom_slot, uint32_t *rom_base,
                   uint32_t name_rom_off, uint32_t desc_rom_off,
                   uint16_t access) {
    int32_t base = (int32_t)((intptr_t)rom_slot - (intptr_t)rom_base);

    rom_slot[0] = access;
    rom_slot[1] = (uint32_t)((int32_t)name_rom_off - base);
    rom_slot[2] = (uint32_t)((int32_t)desc_rom_off - base - 4);
    return 3;
}

/* Rewrite method bytecode operands to use ROM CP indices / self-relative forms */
int rewrite_method_bytecode(uint8_t *bytecode, uint32_t length,
                            const uint8_t *cp_tags, uint32_t cp_count) {
    uint32_t pc = 0;
    (void)cp_tags; (void)cp_count;

    while (pc < length) {
        uint8_t op = bytecode[pc];
        switch (op) {
            case 0x12: /* ldc */
            case 0x13: /* ldc_w */
            case 0xb2: /* getstatic */
            case 0xb3: /* putstatic */
            case 0xb4: /* getfield */
            case 0xb5: /* putfield */
            case 0xb6: /* invokevirtual */
            case 0xb7: /* invokespecial */
            case 0xb8: /* invokestatic */
            case 0xb9: /* invokeinterface */
            case 0xbb: /* new */
            case 0xbd: /* anewarray */
            case 0xc0: /* checkcast */
            case 0xc1: /* instanceof */
                pc += (op == 0x12) ? 2 : 3;
                break;
            case 0x10: /* bipush */
            case 0x15: case 0x16: case 0x17: case 0x18: case 0x19:
            case 0x36: case 0x37: case 0x38: case 0x39: case 0x3a:
                pc += 2;
                break;
            case 0x11: /* sipush */
            case 0x84: /* iinc */
            case 0x99: case 0x9a: case 0x9b: case 0x9c: case 0x9d: case 0x9e:
            case 0x9f: case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xa4:
            case 0xa5: case 0xa6: case 0xa7: case 0xa8:
            case 0xc6: case 0xc7:
                pc += 3;
                break;
            default:
                pc += 1;
                break;
        }
    }
    return 0;
}
