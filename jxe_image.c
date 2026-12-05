#define _GNU_SOURCE
#include "jxe_rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define JXE_MAGIC "J99J"
#define HEADER_SIZE 0x30

/* Write J99J header */
static void write_j99j_header(uint8_t *buf, jxe_image_t *img, uint32_t data_size) {
    memcpy(buf, JXE_MAGIC, 4);
    buf[4] = 0x06; buf[5] = 0x09; buf[6] = 0x09; buf[7] = 0x06;
    uint32_t *u32 = (uint32_t *)buf;
    u32[2] = 0x01681338;
    u32[3] = 0x0000178a;
    u32[4] = 0xffffffc0;
    u32[5] = 0x0000001c;
    u32[6] = data_size;
    u32[7] = 0;
    memcpy(buf + 0x20, img->uuid, 16);
}

static uint32_t write_class_directory(uint8_t *buf, jxe_image_t *img, uint32_t base_offset) {
    uint32_t *dir = (uint32_t *)(buf + HEADER_SIZE);
    uint32_t i;
    (void)base_offset;
    for (i = 0; i < img->class_count; i++) {
        dir[i * 2]     = img->classes[i].rom_offset;
        dir[i * 2 + 1] = img->classes[i].rom_offset + img->classes[i].rom_size;
    }
    return HEADER_SIZE + img->class_count * 8;
}

int jxe_build_rom_image(jxe_image_t *img, uint8_t **out_buf, uint32_t *out_size) {
    uint32_t total = HEADER_SIZE + img->class_count * 8;
    uint32_t i;
    for (i = 0; i < img->class_count; i++) {
        total += img->classes[i].rom_size;
    }
    total = (total + 7) & ~7U;
    uint8_t *buf = calloc(1, total);
    if (!buf) return JXE_ERR_ALLOC;
    write_j99j_header(buf, img, total);
    uint32_t dir_end = write_class_directory(buf, img, HEADER_SIZE);
    uint32_t cursor = dir_end;
    for (i = 0; i < img->class_count; i++) {
        img->classes[i].rom_offset = cursor;
        if (img->classes[i].rom_data && img->classes[i].rom_size > 0) {
            memcpy(buf + cursor, img->classes[i].rom_data, img->classes[i].rom_size);
        }
        cursor += img->classes[i].rom_size;
    }
    *out_buf = buf;
    *out_size = total;
    return JXE_SUCCESS;
}

int jxe_write_manifest(jxe_image_t *img, char *buf, size_t buf_size) {
    int n = snprintf(buf, buf_size,
        "ImageVersion2004/12/09.A.9\n"
        "bigEndian%d\n"
        "interpretable%d\n"
        "posIndependent%d\n"
        "jxeName%s\n"
        "uuid%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X\n"
        "builderNamejar2jxe\n"
        "builderVersion2.3\n"
        "buildDate%ld\n"
        "containsJCLs1\n"
        "requiresToolsExtDir0\n"
        "startupClass%s\n"
        "vmOption-jcl:foun10\n"
        "vmOption-Djava.ext.dirs=\n",
        img->big_endian, img->interpretable, img->pos_independent,
        img->jxe_name ? img->jxe_name : "output",
        img->uuid[0], img->uuid[1], img->uuid[2], img->uuid[3],
        img->uuid[4], img->uuid[5], img->uuid[6], img->uuid[7],
        img->uuid[8], img->uuid[9], img->uuid[10], img->uuid[11],
        img->uuid[12], img->uuid[13], img->uuid[14], img->uuid[15],
        (long)time(NULL),
        img->startup_class ? img->startup_class : "");
    return (n > 0 && (size_t)n < buf_size) ? 0 : -1;
}

int jxe_write_zip(const char *path, const uint8_t *rom_data, uint32_t rom_size,
                  const char *manifest) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    uint8_t lfh[30] = {0};
    lfh[0] = 0x50; lfh[1] = 0x4b; lfh[2] = 0x03; lfh[3] = 0x04;
    lfh[4] = 0x14;
    uint16_t name_len = 11;
    memcpy(lfh + 26, &name_len, 2);
    uint32_t crc = 0;
    memcpy(lfh + 14, &crc, 4);
    memcpy(lfh + 18, &rom_size, 4);
    memcpy(lfh + 22, &rom_size, 4);
    fwrite(lfh, 1, 30, f);
    fwrite("rom.classes", 1, 11, f);
    fwrite(rom_data, 1, rom_size, f);
    uint32_t mf_size = strlen(manifest);
    uint8_t lfh2[30] = {0};
    lfh2[0] = 0x50; lfh2[1] = 0x4b; lfh2[2] = 0x03; lfh2[3] = 0x04;
    lfh2[4] = 0x14;
    uint16_t mf_name_len = 15;
    memcpy(lfh2 + 26, &mf_name_len, 2);
    memcpy(lfh2 + 18, &mf_size, 4);
    memcpy(lfh2 + 22, &mf_size, 4);
    fwrite(lfh2, 1, 30, f);
    fwrite("META-INF/JXE.MF", 1, 15, f);
    fwrite(manifest, 1, mf_size, f);
    uint32_t cd_offset = 30 + 11 + rom_size;
    uint8_t cd[46] = {0};
    cd[0] = 0x50; cd[1] = 0x4b; cd[2] = 0x01; cd[3] = 0x02;
    cd[4] = 0x14;
    memcpy(cd + 28, &name_len, 2);
    memcpy(cd + 20, &rom_size, 4);
    memcpy(cd + 24, &rom_size, 4);
    fwrite(cd, 1, 46, f);
    fwrite("rom.classes", 1, 11, f);
    uint8_t eocd[22] = {0};
    eocd[0] = 0x50; eocd[1] = 0x4b; eocd[2] = 0x05; eocd[3] = 0x06;
    uint16_t entries = 2;
    memcpy(eocd + 8, &entries, 2);
    memcpy(eocd + 10, &entries, 2);
    uint32_t cd_size = 46 + 11;
    memcpy(eocd + 12, &cd_size, 4);
    memcpy(eocd + 16, &cd_offset, 4);
    fwrite(eocd, 1, 22, f);
    fclose(f);
    return 0;
}

void jxe_image_init(jxe_image_t *img) {
    memset(img, 0, sizeof(*img));
    img->interpretable = 1;
    img->pos_independent = 1;
    img->big_endian = 0;
    uint8_t default_uuid[16] = {
        0xbf, 0x07, 0x77, 0x40, 0x67, 0x6a, 0x11, 0xe5,
        0x80, 0x35, 0x81, 0x50, 0x1d, 0xb1, 0x8f, 0xb4
    };
    memcpy(img->uuid, default_uuid, 16);
}

int jxe_image_add_class(jxe_image_t *img, const uint8_t *bytes, uint32_t len,
                        const char *name, uint32_t *rom_data, uint32_t rom_size) {
    if (img->class_count >= MAX_CLASSES) return -1;
    class_entry_t *e = &img->classes[img->class_count++];
    e->class_bytes = bytes;
    e->class_length = len;
    e->class_name = name ? strdup(name) : NULL;
    e->rom_data = rom_data;
    e->rom_size = rom_size;
    return 0;
}

void jxe_image_set_startup(jxe_image_t *img, const char *class_name) {
    free(img->startup_class);
    img->startup_class = class_name ? strdup(class_name) : NULL;
}

void jxe_image_set_name(jxe_image_t *img, const char *name) {
    free(img->jxe_name);
    img->jxe_name = name ? strdup(name) : NULL;
}
