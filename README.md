# Embedded image processing on a RISC-V board

Bare-metal C image-processing system for the **DTEK-V** board (a RISC-V soft-core CPU on an FPGA, `rv32imzicsr`). The program runs with no operating system and no standard library. A photo is uploaded to the board, filtered in place, and downloaded back to the PC.

Mini-project for **IS1200 Computer Hardware Engineering**, KTH, autumn 2026. Built by **Raghav Vijay** and **Ighor Halmenschlager Reis** (group 34).

![Filters applied to a CC0 photo](docs/demo/coffee_filters.png)

*Output from the filter code in `src/filters.c`, run unchanged through the PC demo harness. Photo: Rachel Michetti, CC0 (via scikit-image).*

## Features

- **12 filters:** Gaussian blur, sharpen, Sobel edge detection and gray emboss (each in **3×3 and 5×5** versions), plus negative, grayscale, threshold and auto-contrast.
- **Chained filters:** two image buffers trade places after every operation, so each filter's output becomes the next filter's input.
- **Board controls:** switches choose a filter, a button applies it; LEDs mirror the switches; the 7-segment displays show `BUSY`, `DONE`, `NOT VALID`, `PHOTO TOO LARGE`, `END` and `OUTPUT`. Every device is read or written directly at its hardware address.
- **Hardware performance counters:** before and after each filter, `clear_counters()` / `read_counters()` reset and read the RISC-V CSRs, reporting **cycles, instructions retired, memory instructions, I-/D-cache misses, I-/D-cache stalls, data-hazard stalls and ALU stalls**.
- **Image size check:** the program reads the PNG header (width and height) and rejects images too large for the memory between the input and output addresses.

| Switch | Filter | Switch | Filter |
|---|---|---|---|
| 0 | Gaussian blur 3×3 | 6 | Gray emboss 5×5 |
| 1 | Sharpen 3×3 | 7 | Sobel 5×5 |
| 2 | Gray emboss 3×3 | 8 | Negative |
| 3 | Sobel 3×3 | 9 | Grayscale |
| 4 | Gaussian blur 5×5 | 10 | Threshold |
| 5 | Sharpen 5×5 | 11 | Auto-contrast |

Suggested combinations: photo enhancement `11 → 1`, edge detection `0 → 3 → 10`, manga `3 → 10`, neon sketch `11 → 3`.

![Filters applied to a public-domain photo](docs/demo/rocket_filters.png)

## Repository layout

| Path | Contents |
|---|---|
| `src/` | Our code: `main.c` (control loop, I/O, buffer management, performance counters), `filters.c` (all filters), `image.c` |
| `course-provided/` | Boot code, linker script, `dtekv-lib` and `softfloat.a` supplied by the course (licence in `COPYING`) |
| `host-demo/` | `host_demo.c`, a small harness added later for this portfolio; it runs the filters on a PC |
| `docs/` | Project report (`report.pdf`), step-by-step board instructions (`run-on-board.txt`), demo images |

## Try the filters without the board

```bash
make demo                                    # builds ./host_demo with GCC
convert photo.png -depth 8 RGB:in.rgb        # ImageMagick: PNG -> raw RGB
./host_demo in.rgb out.rgb 600 400 0 3 10    # width height, then filter numbers
convert -size 600x400 -depth 8 RGB:out.rgb out.png
```

## Run on the DTEK-V board

Needs the RISC-V GCC toolchain (`riscv32-unknown-elf-`) and the course's `dtekv-tools`. Build with `make`, then follow [`docs/run-on-board.txt`](docs/run-on-board.txt) to upload the image, run, and download the result.

## Who did what

We designed, tested and debugged the system together. Raghav implemented most of the main program (`main.c`) and the buffer-management system; Ighor focused on choosing and implementing the filters and finding filter combinations.
