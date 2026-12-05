#include "jxe_rom.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* Minimal valid class file bytes (empty class) for smoke test */
static const uint8_t minimal_class[] = {
    0xCA, 0xFE, 0xBA, 0xBE,  /* magic */
    0x00, 0x00,              /* minor */
    0x00, 0x32,              /* major (50) */
    0x00, 0x01,              /* cp_count = 1 */
    0x00, 0x21,              /* access flags */
    0x00, 0x00,              /* this_class */
    0x00, 0x00,              /* super_class */
    0x00, 0x00,              /* interfaces_count */
    0x00, 0x00,              /* fields_count */
    0x00, 0x00,              /* methods_count */
    0x00, 0x00               /* attributes_count */
};

int main(void) {
    uint32_t output[256];
    int result;

    memset(output, 0, sizeof(output));

    result = j9bcutil_createRomClass(
        minimal_class, sizeof(minimal_class),
        output, sizeof(output),
        NULL, NULL, 0, NULL, 0);

    printf("createRomClass result: %d\n", result);
    printf("output[0] (size): %u\n", output[0]);
    printf("output[0x18] (flags): 0x%08x\n", output[0x18]);

    if (result == JXE_SUCCESS && output[0] >= 0x68) {
        printf("SMOKE TEST PASSED\n");
        return 0;
    } else {
        printf("SMOKE TEST FAILED\n");
        return 1;
    }
}
