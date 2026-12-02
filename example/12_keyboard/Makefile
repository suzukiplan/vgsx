VGSX_ROOT = ../..

all:
	cd ${VGSX_ROOT}/tools && make
	$(MAKE) execute

clean:
	rm -f program.rom program.elf font.chr palette.bin tone.h

execute: program.rom
	${VGSX_ROOT}/tools/sdl2/vgsx program.rom

program.rom: program.elf font.chr palette.bin
	${VGSX_ROOT}/tools/makerom/makerom \
		-c palette.bin \
		-g font.chr \
		-e program.elf \
		-o program.rom

program.elf: program.c tone.h ../../lib/libc.a ../../lib/vgs_io.h ../../lib/vgs_midi.h
	m68k-elf-gcc -m68030 -O2 -I${VGSX_ROOT}/lib -o $@ $< -L${VGSX_ROOT}/lib -T${VGSX_ROOT}/lib/linker.ld -Wl,-ecrt0

font.chr: font.bmp
	${VGSX_ROOT}/tools/bmp2chr/bmp2chr $< $@

palette.bin: font.bmp
	${VGSX_ROOT}/tools/bmp2pal/bmp2pal $< $@

tone.h: tone.fui convert-tone.py
	python3 convert-tone.py $< $@

.PHONY: all clean execute
