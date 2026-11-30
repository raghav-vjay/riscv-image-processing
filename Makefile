SRC_DIR ?= ./
OBJ_DIR ?= ./
SOURCES ?= $(shell find src course-provided -name '*.c' -or -name '*.S')
OBJECTS ?= $(addsuffix .o, $(basename $(notdir $(SOURCES))))
LINKER ?= course-provided/dtekv-script.lds

TOOLCHAIN ?= riscv32-unknown-elf-

CFLAGS ?= -Wall -nostdlib -O3 -mabi=ilp32 -march=rv32imzicsr -fno-builtin -Isrc -Icourse-provided


build: clean main.bin

main.elf: 
	$(TOOLCHAIN)gcc -c $(CFLAGS) $(SOURCES)
	$(TOOLCHAIN)ld -o $@ -T $(LINKER) $(filter-out boot.o, $(OBJECTS)) course-provided/softfloat.a

main.bin: main.elf
	$(TOOLCHAIN)objcopy --output-target binary $< $@
	$(TOOLCHAIN)objdump -D $< > $<.txt

clean:
	rm -f *.o *.elf *.bin *.elf.txt host_demo

TOOL_DIR ?= ./tools
run: main.bin
	make -C $(TOOL_DIR) "FILE_TO_RUN=$(CURDIR)/$<"


# Run the same filters on a PC (no board needed): make demo
demo:
	gcc -O2 -Wall -Isrc host-demo/host_demo.c src/filters.c src/image.c -lm -o host_demo
