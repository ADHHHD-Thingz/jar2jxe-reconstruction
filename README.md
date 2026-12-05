# jar2jxe Reconstruction

Clean-room reconstruction of the IBM J9 `jar2jxe` ROM-class generation pipeline.

This is a reverse-engineered, recompilable implementation of the core logic that converts Java class files into the proprietary JXE (romized) format used by older IBM J9 VMs (notably on embedded platforms such as the RNS850/MMI3G).

## Status

- Core pipeline structure recovered and implemented
- Self-relative constant-pool encodings for all standard CP tags
- Method and field body rewriting framework
- Multi-class JXE image builder with J99J header
- ZIP container + META-INF/JXE.MF generation
- Startup class marking
- Compiles and passes smoke tests

This is **not** a byte-identical clone of the original proprietary tool. It is a functional reconstruction based on decompilation of the original ARM binaries.

## Building

```bash
make
```

Produces `libjxe_rom.a`.

## Testing

```bash
make
./test_rom      # single-class smoke test
./test_image    # multi-class image test
```

## Layout

- `jxe_rom.h` — public API, constants, structures
- `create_rom_class.c` — main pipeline orchestrator
- `cp_rewrite.c` — constant-pool specialization and self-relative encodings
- `layout_fixup.c` — ROM header flags and pointer tables
- `method_field.c` — method/field emission and bytecode rewriting
- `jxe_image.c` — multi-class JXE image builder (J99J header, class directory, ZIP)
- `test_rom.c` — single-class smoke test
- `test_image.c` — multi-class image test

## Multi-class API

```c
jxe_image_t *img = calloc(1, sizeof(jxe_image_t));
jxe_image_init(img);
jxe_image_set_name(img, "myapp");
jxe_image_set_startup(img, "com.example.Main");
jxe_image_add_class(img, class_bytes, len, "com/example/Main", rom_data, rom_size);

uint8_t *rom_buf;
uint32_t rom_size;
jxe_build_rom_image(img, &rom_buf, &rom_size);

char manifest[2048];
jxe_write_manifest(img, manifest, sizeof(manifest));
jxe_write_zip("output.jxe", rom_buf, rom_size, manifest);
```

## License

This reconstruction is provided for research and interoperability purposes.
The original IBM J9 / jar2jxe binaries remain proprietary.
