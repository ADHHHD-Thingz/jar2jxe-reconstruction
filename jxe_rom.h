#ifndef JXE_ROM_H
#define JXE_ROM_H

#include <stdint.h>
#include <stddef.h>

/* Error codes observed from decompilation */
#define JXE_SUCCESS          0
#define JXE_ERR_BUFFER_SMALL -2
#define JXE_ERR_READ_FAIL    -3
#define JXE_ERR_VERIFY       -4
#define JXE_ERR_ALLOC        -9   /* 0xfffffff9 */

/* Constant pool tags (from bytecode transform switch) */
#define CP_UTF8              1
#define CP_INTEGER           3
#define CP_FLOAT             4
#define CP_LONG              5
#define CP_DOUBLE            6
#define CP_CLASS             7
#define CP_STRING            8
#define CP_FIELDREF          9
#define CP_METHODREF         10
#define CP_INTERFACEMETHODREF 11
#define CP_NAMEANDTYPE       12

/* ROM header flags (from FUN_10016a64) */
#define ROM_FLAG_METHODS     0x0001
#define ROM_FLAG_FIELDS      0x0002
#define ROM_FLAG_EXTRA1      0x0004
#define ROM_FLAG_EXTRA2      0x0008
#define ROM_FLAG_EXTRA3      0x0010
#define ROM_FLAG_PTR_TABLE   0x0040
#define ROM_FLAG_EXTRA4      0x0080

/* Simplified context structures based on observed offsets */
typedef struct {
    void *vm_context;
    uint32_t *output_buffer;
    uint32_t buffer_size;
    uint32_t current_offset;
    uint32_t flags;
} jxe_context_t;

typedef struct {
    uint32_t size;           /* total ROM class size */
    uint32_t flags;          /* ROM_FLAG_* */
} jxe_rom_class_header_t;

/* Core pipeline functions */
int j9bcutil_createRomClass(
    const uint8_t *class_bytes,
    uint32_t class_length,
    uint32_t *output,
    uint32_t output_size,
    void *vm,
    void *class_ctx,
    uint32_t options,
    void *profile,
    uint32_t unused
);

int j9bcutil_createRomClassEndian(
    const uint8_t *class_bytes,
    uint32_t class_length,
    uint32_t *output,
    uint32_t output_size,
    void *vm,
    void *class_ctx,
    uint32_t options,
    void *profile,
    uint32_t unused,
    void *extra1,
    void *extra2
);

/* Extended CP emitter context */
typedef struct {
    uint32_t *rom_base;
    uint8_t *stream;
    uint32_t *cursor;
    uint8_t *used_map;
} rom_cp_emitter_t;

int emit_cp_entry(rom_cp_emitter_t *e, uint8_t tag, uint32_t index,
                  uint32_t v1, uint32_t v2, uint16_t class_idx);

int emit_rom_method(uint32_t *rom_slot, uint32_t *rom_base,
                    uint32_t name_rom_off, uint32_t desc_rom_off,
                    uint32_t bytecode_rom_off, uint16_t access);

int emit_rom_field(uint32_t *rom_slot, uint32_t *rom_base,
                   uint32_t name_rom_off, uint32_t desc_rom_off,
                   uint16_t access);

int rewrite_method_bytecode(uint8_t *bytecode, uint32_t length,
                            const uint8_t *cp_tags, uint32_t cp_count);

#endif /* JXE_ROM_H */
