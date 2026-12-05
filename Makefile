CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g

OBJS = create_rom_class.o cp_rewrite.o layout_fixup.o method_field.o jxe_image.o

all: libjxe_rom.a test_rom test_image

libjxe_rom.a: $(OBJS)
	ar rcs $@ $(OBJS)

test_rom: test_rom.c libjxe_rom.a
	$(CC) $(CFLAGS) -o $@ test_rom.c -L. -ljxe_rom

test_image: test_image.c libjxe_rom.a
	$(CC) $(CFLAGS) -o $@ test_image.c -L. -ljxe_rom

%.o: %.c jxe_rom.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o libjxe_rom.a test_rom test_image

.PHONY: all clean
