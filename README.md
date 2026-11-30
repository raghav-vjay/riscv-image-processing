# RISC-V Image Processing

**Bare-metal C image-processing firmware for a RISC-V soft-core CPU on an FPGA board.** Upload a photo, chain any of 12 convolution and pixel filters using the board's switches, read hardware performance counters for every filter, and download the result.

`C` · `RISC-V (rv32imzicsr)` · `bare metal` · `memory-mapped I/O` · `image convolution` · `performance counters`

![Real board output: grayscale emboss (left) next to the original photo (right)](docs/images/board-emboss-before-after.jpg)
*Output of the firmware running on the DTEK-V board, photographed on the lab monitor: grayscale emboss (left), original (right).*

## Features

- **12 filters:** Gaussian blur, sharpen, Sobel edge detection and grayscale emboss, each in **3×3 and 5×5** versions, plus negative, grayscale, threshold and automatic contrast.
- **Filter chaining without extra memory:** two image buffers trade places after every operation, so any sequence of filters runs in place.
- **No operating system:** switches, push button, LEDs and 7-segment displays are driven by reading and writing their hardware addresses directly, with no OS and no standard library.
- **Hardware performance profiling:** before and after each filter, the program resets and reads the CPU's built-in counters (cycles, retired instructions, memory instructions, I-/D-cache misses and stalls, data-hazard stalls, ALU stalls).
- **Robust controls:** status messages on the 7-segment display (`BUSY`, `DONE`, `NOT VALID`, `PHOTO TOO LARGE`, `OUTPUT`), and the program reads the PNG header to reject images that don't fit in memory.
- **Testable on a PC:** the filter code builds natively for unit tests and a demo program, with no board needed.

## Results

### On the board

Photographed on the lab monitor during testing. Each image was uploaded to the board, processed by the firmware, downloaded as raw RGB and rebuilt as a PNG.

![Outline effect on the board (left) next to the original (right)](docs/images/board-outline-comparison.jpg)
*Outline / sketch effect: edge detection keeps the contours and removes most of the shading. Our everyday test image.*

| Edge detail | High-contrast threshold | Negative on pixel art |
| :---: | :---: | :---: |
| <img src="docs/images/board-edge-detail.jpg" width="270" alt="Edge detail output on the board"> | <img src="docs/images/board-high-contrast.jpg" width="270" alt="High-contrast threshold output on the board"> | <img src="docs/images/board-pixel-art-negative.jpg" width="200" alt="Pixel art after the negative filter"> |
| Fine texture and edges stand out against dark regions. | Thresholding splits the image into pure black and white. | Every RGB channel is inverted, giving complementary colours. |

These photos document real runs; the exact filter chain used for each one wasn't recorded.

### Reproducible filter chains

Every panel below is the direct output of `src/filters.c`, built for the PC and run with [`host-demo/make_gallery.py`](host-demo/make_gallery.py) (CC0 photo):

![Filter chains on a CC0 photo](docs/images/pc-demo-coffee.png)

### Test images

[`examples/`](examples) holds the images we test with: `char64.png` (64×64 pixel art, which uploads in seconds over JTAG), `charizard.png`, `cat.png`, `kth.png`, `music.png` (a scanned music score for threshold tests), `coffee.png` (the gallery photo) and `output.png` (a sample downloaded result).

## Architecture

```text
Host computer                                   DTEK-V board (RISC-V on FPGA)
─────────────                                   ─────────────────────────────
PNG ──► header (24 B) + raw RGB ──JTAG upload──► read width/height from header
                                                        │
                                                 switches select filter
                                                        │
                                                 apply filter ──► swap buffers ─┐
                                                        ▲                      │
                                                        └──── chain again ◄────┘
                                                        │
PNG ◄── rebuild ◄── raw RGB ◄────JTAG download── final image + perf counters
```

| Address | Purpose |
|---|---|
| `0x02000000` | PNG header (width and height) |
| `0x02000100` | Input buffer |
| `0x03000000` | Output buffer and final download location |

The board works on uncompressed RGB data, not PNG decoding; the host converts images in both directions with ImageMagick.

### Design decisions

- **Swap pointers, not pixels:** after each filter the input and output buffer pointers trade places, so chaining another filter costs nothing extra and only two buffers are ever needed.
- **Size check before anything runs:** width and height are read from the PNG header, and an image bigger than the gap between the two buffers (`0x03000000 − 0x02000100` ≈ 16.7 MB) is rejected with a message on the display.
- **Safe convolution:** each kernel skips the 1- or 2-pixel border it can't cover (those pixels are copied unchanged) and clamps every result to 0–255.
- **64-bit counters on a 32-bit CPU:** each hardware counter is read as two 32-bit halves (`mcycle` / `mcycleh` and so on), joined, and printed to the JTAG terminal after every filter.

## Getting started

**On a PC (no hardware):**

```bash
make test                                       # unit tests for the filters
make demo                                       # builds ./host_demo
convert examples/cat.png -depth 8 RGB:in.rgb    # PNG -> raw RGB (870 x 566)
./host_demo in.rgb out.rgb 870 566 0 3 10       # width height, then filter numbers
convert -size 870x566 -depth 8 RGB:out.rgb out.png
```

**On the DTEK-V board:** needs the `riscv32-unknown-elf-` GCC toolchain and the DTEK-V JTAG tools. Run `make`, then follow [docs/board-workflow.txt](docs/board-workflow.txt) (upload → run → choose filters → download).

| Switch value | Filter | Switch value | Filter |
|---|---|---|---|
| 0 | Gaussian blur 3×3 | 6 | Grayscale emboss 5×5 |
| 1 | Sharpen 3×3 | 7 | Sobel 5×5 |
| 2 | Grayscale emboss 3×3 | 8 | Negative |
| 3 | Sobel 3×3 | 9 | Grayscale |
| 4 | Gaussian blur 5×5 | 10 | Threshold |
| 5 | Sharpen 5×5 | 11 | Automatic contrast |

Useful chains: photo enhancement `11 → 1` · edge detection `0 → 3 → 10` · line art `3 → 10` · high-contrast black and white `9 → 11 → 10`.

## Project structure

| Path | Contents |
|---|---|
| `src/main.c` | Control loop, hardware I/O, buffer management, performance counters |
| `src/filters.c` | Convolution kernels and pixel transforms |
| `tests/` | Unit tests for the filters, run on a PC |
| `host-demo/` | Program that runs the filters on a PC, and the script that builds the gallery |
| `examples/` | Test images |
| `course-provided/` | Boot code, linker script, platform library and soft-float library (see `COPYING`) |
| `docs/` | Project report, board workflow, images |

## Background

Built as the mini-project for **IS1200 Computer Hardware Engineering** at KTH Royal Institute of Technology (autumn 2026), by **Raghav Vijay** and **[Ighor Halmenschlager Reis](https://github.com/Ighorreis97)**. Raghav implemented most of the main program and the buffer-management system; Ighor focused on the filters, filter combinations and the unit tests. Design and testing were shared. Board photos are from our hardware test sessions; files in `course-provided/` belong to the course authors.

---
*Raghav Vijay · BSc Information and Communication Technology, KTH · [github.com/raghav-vjay](https://github.com/raghav-vjay)*
