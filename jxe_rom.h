#ifndef JXE_ROM_H
#define JXE_ROM_H

#include <stdint.h>
#include <stddef.h>

#define JXE_SUCCESS          0
#define JXE_ERR_BUFFER_SMALL -2
#define JXE_ERR_READ_FAIL    -3
#define JXE_ERR_VERIFY       -4
#define JXE_ERR_ALLOC        -9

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

#define ROM_FLAG_METHODS     0x0001
#define ROM_FLAG_FIELDS      0x0002
#define ROM_FLAG_EXTRA1      0x0004
#define ROM_FLAG_EXTRA2      0x0008
#define ROM_FLAG_EXTRA3      0x0010
#define ROM_FLAG_PTR_TABLE   0x0040
#define ROM_FLAG_EXTRA4      0x0080

#define MAX_CLASSES 4096

typedef struct {
    void *vm_context;
    uint32_t *output_buffer;
    uint32_t buffer_size;
    uint32_t current_offset;
    uint32_t flags;
} jxe_context_t;

typedef struct {
    uint32_t size;
    uint32_t flags;
} jxe_rom_class_header_t;

typedef struct {
    const uint8_t *class_bytes;
    uint32_t class_length;
    char *class_name;
    uint32_t rom_offset;
    uint32_t rom_size;
    uint32_t *rom_data;
} class_entry_t;

typedef struct {
    class_entry_t classes[MAX_CLASSES];
    uint32_t class_count;
    char *startup_class;
    char *jxe_name;
    uint8_t uuid[16];
    int big_endian;
    int interpretable;
    int pos_independent;
} jxe_image_t;

typedef struct {
    uint32_t *rom_base;
    uint8_t *stream;
    uint32_t *cursor;
    uint8_t *used_map;
} rom_cp_emitter_t;

int j9bcutil_createRomClass(const uint8_t *class_bytes, uint32_t class_length,
    uint32_t *output, uint32_t output_size, void *vm, void *class_ctx,
    uint32_t options, void *profile, uint32_t unused);

int j9bcutil_createRomClassEndian(const uint8_t *class_bytes, uint32_t class_length,
    uint32_t *output, uint32_t output_size, void *vm, void *class_ctx,
    uint32_t options, void *profile, uint32_t unused, void *extra1, void *extra2);

int emit_cp_entry(rom_cp_emitter_t *e, uint8_t tag, uint32_t index,
                  uint32_t v1, uint32_t v2, uint16_t class_idx);
int emit_rom_method(uint32_t *rom_slot, uint32_t *rom_base,
                    uint32_t name_rom_off, uint32_t desc_rom_off,
                    uint32_t bytecode_rom_off, uint16_t access);
int emit_rom_field(uint32_t *rom_slot, uint32_t *rom_base,
                   uint32_t name_rom_off, uint32_t desc_rom_off, uint16_t access);
int rewrite_method_bytecode(uint8_t *bytecode, uint32_t length,
                            const uint8_t *cp_tags, uint32_t cp_count);

void jxe_image_init(jxe_image_t *img);
int jxe_image_add_class(jxe_image_t *img, const uint8_t *bytes, uint32_t len,
                        const char *name, uint32_t *rom_data, uint32_t rom_size);
void jxe_image_set_startup(jxe_image_t *img, const char *class_name);
void jxe_image_set_name(jxe_image_t *img, const char *name);
int jxe_build_rom_image(jxe_image_t *img, uint8_t **out_buf, uint32_t *out_size);
int jxe_write_manifest(jxe_image_t *img, char *buf, size_t buf_size);
int jxe_write_zip(const char *path, const uint8_t *rom_data, uint32_t rom_size,
                  const char *manifest);

#endif
