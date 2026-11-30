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
	rm -f *.o *.elf *.bin *.elf.txt host_demo tests/filter_tests

TOOL_DIR ?= ./tools
run: main.bin
	make -C $(TOOL_DIR) "FILE_TO_RUN=$(CURDIR)/$<"


# Run the same filters on a PC (no board needed): make demo
demo:
	gcc -O2 -Wall -Isrc host-demo/host_demo.c src/filters.c src/image.c -lm -o host_demo

# Unit-test the filters on a PC: make test
test:
	gcc -O2 -Wall -Isrc tests/filter_tests.c src/filters.c src/image.c -lm -o tests/filter_tests
	./tests/filter_tests
