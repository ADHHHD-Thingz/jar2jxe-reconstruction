#include "jxe_rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    jxe_image_t *img = calloc(1, sizeof(jxe_image_t));
    if (!img) { printf("alloc failed\n"); return 1; }

    uint8_t *rom_buf = NULL;
    uint32_t rom_size = 0;
    char manifest[2048];
    int result;

    jxe_image_init(img);
    jxe_image_set_name(img, "lsd");
    jxe_image_set_startup(img, "de.dreisoft.lsd.LSD");

    uint32_t dummy_rom[16];
    memset(dummy_rom, 0, sizeof(dummy_rom));
    dummy_rom[0] = 0x68;

    jxe_image_add_class(img, NULL, 0, "TestClass", dummy_rom, sizeof(dummy_rom));

    result = jxe_build_rom_image(img, &rom_buf, &rom_size);
    printf("build_rom_image: %d, size=%u\n", result, rom_size);

    if (result == 0 && rom_buf) {
        printf("Magic: %.4s\n", rom_buf);
        int uuid_ok = (memcmp(rom_buf + 0x20, img->uuid, 16) == 0);
        printf("UUID match: %s\n", uuid_ok ? "YES" : "NO");

        jxe_write_manifest(img, manifest, sizeof(manifest));
        int startup_ok = (strstr(manifest, "de.dreisoft.lsd.LSD") != NULL);
        printf("Manifest startup: %s\n", startup_ok ? "FOUND" : "MISSING");

        result = jxe_write_zip("/tmp/test_output.jxe", rom_buf, rom_size, manifest);
        printf("write_zip: %d\n", result);

        free(rom_buf);
        free(img);

        if (uuid_ok && startup_ok && result == 0) {
            printf("IMAGE TEST PASSED\n");
            return 0;
        }
    }
    free(img);
    printf("IMAGE TEST FAILED\n");
    return 1;
}
