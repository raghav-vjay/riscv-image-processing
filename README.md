# Embedded Image Processing on a RISC-V Board

Bare-metal C image processing on the DTEK-V board, a RISC-V CPU running on an FPGA: upload a photo, chain filters using the board's switches, then download the result.

| Course | Term | Type | Tools |
|---|---|---|---|
| IS1200 Computer Hardware Engineering, KTH | Autumn 2026 | Team of 2 (with Ighor Halmenschlager Reis) | C, RISC-V (`rv32imzicsr`), FPGA board |

![Filters applied to a CC0 photo](docs/demo/coffee-filters.png)

*Output of `src/filters.c`, run unchanged through the PC demo harness. Photo: Rachel Michetti, CC0 (via scikit-image).*

## Highlights

- **Bare metal:** no operating system and no standard library; switches, button, LEDs and 7-segment displays are controlled by reading and writing their hardware addresses directly.
- **12 filters, chainable:** Gaussian blur, sharpen, Sobel edge detection and emboss (each in 3×3 and 5×5), plus negative, grayscale, threshold and auto-contrast. Two image buffers trade places after each filter, so filters can run back-to-back.
- **Hardware performance counters:** before and after each filter, the program resets and reads the CPU's counters (cycles, instructions, memory instructions, I-/D-cache misses and stalls, data-hazard and ALU stalls).
- **Robust controls:** status messages on the 7-segment display (`BUSY`, `DONE`, `NOT VALID`, `PHOTO TOO LARGE`, `OUTPUT`), plus a size check that reads the PNG header.

## Contents

| Path | Contents |
|---|---|
| [src/](src) | Our code: `main.c` (control loop, I/O, buffer management, performance counters), `filters.c` (all filters), `image.c` |
| [course-provided/](course-provided) | Boot code, linker script, `dtekv-lib` and `softfloat.a` supplied by the course (licence in `COPYING`) |
| [host-demo/](host-demo) | `host_demo.c`, a small harness added for this portfolio that runs the filters on a PC |
| [docs/](docs) | Project report, step-by-step board instructions, demo images |

| Switch | Filter | Switch | Filter |
|---|---|---|---|
| 0 | Gaussian blur 3×3 | 6 | Gray emboss 5×5 |
| 1 | Sharpen 3×3 | 7 | Sobel 5×5 |
| 2 | Gray emboss 3×3 | 8 | Negative |
| 3 | Sobel 3×3 | 9 | Grayscale |
| 4 | Gaussian blur 5×5 | 10 | Threshold |
| 5 | Sharpen 5×5 | 11 | Auto-contrast |

Suggested chains: photo enhancement `11 → 1`, edge detection `0 → 3 → 10`, manga `3 → 10`, neon sketch `11 → 3`.

## How to run

**On a PC (no board needed):**

```bash
make demo                                    # builds ./host_demo with GCC
convert photo.png -depth 8 RGB:in.rgb        # ImageMagick: PNG -> raw RGB
./host_demo in.rgb out.rgb 600 400 0 3 10    # width height, then filter numbers
convert -size 600x400 -depth 8 RGB:out.rgb out.png
```

**On the DTEK-V board:** needs the RISC-V GCC toolchain (`riscv32-unknown-elf-`) and the course's `dtekv-tools`. Build with `make`, then follow [docs/run-on-board.txt](docs/run-on-board.txt).

![Filters applied to a public-domain photo](docs/demo/rocket-filters.png)

## Notes & credits

- **Team split:** we designed, tested and debugged together. Raghav implemented most of the main program (`main.c`) and the buffer-management system; Ighor focused on the filters and filter combinations.
- Files in `course-provided/` are © the course authors (see `COPYING`).

---
*Part of [Raghav Vijay's portfolio](https://github.com/raghav-vjay) · BSc Information and Communication Technology, KTH Royal Institute of Technology*
