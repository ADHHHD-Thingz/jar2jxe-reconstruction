# jar2jxe Reconstruction

Clean-room reconstruction of the IBM J9 `jar2jxe` ROM-class generation pipeline.

This is a reverse-engineered, recompilable implementation of the core logic that converts Java class files into the proprietary JXE (romized) format used by older IBM J9 VMs (notably on embedded platforms such as the RNS850/MMI3G).

## Status

- Core pipeline structure recovered and implemented
- Self-relative constant-pool encodings for all standard CP tags
- Method and field body rewriting framework
- Compiles and passes basic smoke test

This is **not** a byte-identical clone of the original proprietary tool. It is a functional reconstruction based on decompilation of the original ARM binaries.

## Building

```bash
make
```

Produces `libjxe_rom.a`.

## Testing

```bash
make test_rom
./test_rom
```

## Layout

- `jxe_rom.h` — public API, constants, structures
- `create_rom_class.c` — main pipeline orchestrator
- `cp_rewrite.c` — constant-pool specialization and self-relative encodings
- `layout_fixup.c` — ROM header flags and pointer tables
- `method_field.c` — method/field emission and bytecode rewriting
- `test_rom.c` — smoke test

## License

This reconstruction is provided for research and interoperability purposes.
The original IBM J9 / jar2jxe binaries remain proprietary.
