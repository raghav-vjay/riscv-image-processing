# RISC-V Image Processing

**Photo filters that run directly on a RISC-V processor: no operating system, no libraries, just C talking to the hardware.**

We wanted to see how far a tiny soft-core CPU on an FPGA board can go with real images. You upload a photo to the board, pick filters with the physical switches, chain as many as you like, and download the result. Along the way the board measures itself: every filter reports how many clock cycles, instructions and cache misses it cost.

`C` · `RISC-V (rv32imzicsr)` · `bare metal` · `memory-mapped I/O` · `image convolution` · `performance counters`

![Real board output: grayscale emboss (left) next to the original photo (right)](docs/images/board-emboss-before-after.jpg)
*The firmware running on our DTEK-V board, photographed on the lab monitor: grayscale emboss on the left, the original on the right.*

## What it does

- **12 filters** you can pick with the board's switches: Gaussian blur, sharpen, Sobel edge detection and emboss (each as 3×3 and 5×5), plus negative, grayscale, threshold and auto-contrast.
- **Chain them in any order.** Blur, then edge detection, then threshold? Sure. It doesn't need extra memory, however long the chain.
- **Talks straight to the hardware.** Switches, push button, LEDs and the six 7-segment displays are driven by reading and writing their memory addresses directly.
- **Measures its own performance.** After every filter it prints cycles, instructions, memory instructions, cache misses and pipeline stalls to the terminal.
- **Tells you what's going on.** The displays show `BUSY`, `DONE`, `NOT VALID`, `PHOTO TOO LARGE` and `OUTPUT`, and images that don't fit in memory are rejected before anything runs.
- **Tested on a PC too.** The same filter code compiles natively, so it has unit tests and a demo program that need no board.

## Every filter, side by side

All panels below come straight out of our C code (`src/filters.c`), compiled for a PC and run on one of our test images with [`host-demo/make_gallery.py`](host-demo/make_gallery.py). The number in each label is the switch setting on the board.

![All 12 filters applied to the cat test image](docs/images/pc-all-filters-cat.png)

A few things worth noticing:
- **3×3 vs 5×5** is clearly visible: the 5×5 sharpen and emboss are much stronger, and the 5×5 Sobel catches far more (noisier) edges.
- **Threshold** turns the image into pure black and white at a fixed cut-off of 127, which is great for scanned documents such as [`examples/music.png`](examples/music.png).
- **Auto-contrast** pushes everything below 30 to pure black and above 225 to pure white, and stretches the values in between across the full 0–255 range. It helps most on flat, washed-out photos.

## On the real board

We tested on the board almost every day while building this. These are photos of the lab monitor after downloading results from the board.

![Outline effect on the board (left) next to the original (right)](docs/images/board-outline-comparison.jpg)
*Our everyday test image: an outline/sketch effect keeps the contours and removes most of the shading.*

| Edge detail | High-contrast threshold | Negative on pixel art |
| :---: | :---: | :---: |
| <img src="docs/images/board-edge-detail.jpg" width="270" alt="Edge detail output on the board"> | <img src="docs/images/board-high-contrast.jpg" width="270" alt="High-contrast threshold output on the board"> | <img src="docs/images/board-pixel-art-negative.jpg" width="200" alt="Pixel art after the negative filter"> |
| Texture and edges pop out against the dark areas. | Thresholding splits the picture into pure black and white. | Every colour channel inverted. The 64×64 pixel art uploads in seconds, so it was our quick test. |

We didn't write down the exact filter chain behind each photo, so the captions describe the effect rather than claim the switch settings.

## Filter chains

Chaining is where it gets fun. Some combinations we used a lot:

![Popular filter chains on a CC0 photo](docs/images/pc-demo-coffee.png)

| Chain | Effect |
|---|---|
| `11 → 1` | Photo enhancement: fix the contrast, then sharpen |
| `0 → 3 → 10` | Clean edge detection: blur away noise, find edges, make them solid |
| `3 → 10` | Line art / manga look |
| `11 → 3` | Neon sketch |
| `9 → 11 → 10` | High-contrast black and white |

## How it works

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

| Address | What lives there |
|---|---|
| `0x02000000` | PNG header (we only need width and height) |
| `0x02000100` | Input buffer |
| `0x03000000` | Output buffer, and where the final image is downloaded from |

The board never decodes PNG. The host converts each image to raw RGB bytes before upload and back to PNG after download (ImageMagick).

### The convolution at the heart of most filters

Blur, sharpen, emboss and Sobel are all the same operation with different weights: for every pixel and colour channel, multiply the 3×3 neighbourhood by a kernel and add it up.

```c
int convolution_3x3(unsigned char *input, int x, int y, int channel,
                    int width, int channels, const int kernel[3][3])
{
    int sum = 0;
    for (int ky = -1; ky <= 1; ky++)
        for (int kx = -1; kx <= 1; kx++) {
            int index  = pixel_index(x + kx, y + ky, channel, width, channels);
            sum += input[index] * kernel[ky + 1][kx + 1];
        }
    return sum;   // the caller normalises and clamps to 0–255
}
```

### Chaining without copying

After each filter the result has to become the next filter's input. Copying 16 MB of pixels would waste time, so we just swap the two pointers:

```c
void swap_buffers(unsigned char **input_buffer, unsigned char **output_buffer)
{
    unsigned char *temp = *input_buffer;
    *input_buffer  = *output_buffer;
    *output_buffer = temp;
}
```

### Talking to the hardware

There's no driver layer: a 7-segment display is just an address. Writing a bit pattern there lights up the segments.

```c
volatile int *display = (volatile int *)(0x04000050 + 16 * display_number);
*display = display_values[10 + value - 'A'];   // e.g. show a letter
```

### Reading the performance counters

The CPU is 32-bit but its counters are 64-bit, so each counter is read as two halves with the `csrr` instruction and printed after every filter:

```c
asm volatile("csrr %0, mcycle"  : "=r"(cycles_low));
asm volatile("csrr %0, mcycleh" : "=r"(cycles_high));
asm volatile("csrr %0, mhpmcounter4"  : "=r"(i_cache_misses_low));
asm volatile("csrr %0, mhpmcounter4h" : "=r"(i_cache_misses_high));
```

The terminal then shows a block like `=== PERFORMANCE COUNTERS ===` with cycles, instructions, memory instructions, I/D-cache misses, I/D-cache stalls, data-hazard stalls and ALU stalls for that filter.

### Design decisions

- **Swap pointers, not pixels:** chaining another filter costs nothing extra, and only two buffers are ever needed.
- **Check the size first:** width and height come from the PNG header, and anything bigger than the gap between the buffers (`0x03000000 − 0x02000100` ≈ 16.7 MB) is rejected with a message on the display.
- **Safe edges:** each kernel skips the 1- or 2-pixel border it can't cover (those pixels are copied as they are), and every result is clamped to 0–255 so nothing overflows.
- **Keep filters pure:** filters only read one buffer and write another, so the same file compiles for the board and for the PC unit tests.

## Testing

The filters have unit tests that run on any PC:

```console
$ make test
4 filter tests passed
```

On the board, we tested with images of very different sizes: the 64×64 pixel art for quick checks, photos for the filters, and the scanned music score for thresholding. All of them are in [`examples/`](examples).

## Skills this project shows

| Area | Where you can see it |
|---|---|
| **Embedded C without an OS** | Memory-mapped I/O for switches, button, LEDs and displays in `src/main.c` |
| **Computer architecture** | Reading the RISC-V CSR performance counters; reasoning about caches and pipeline stalls |
| **Image processing** | Convolution kernels, edge detection, thresholding and contrast stretching in `src/filters.c` |
| **Memory management** | Fixed memory map, pointer-swap buffering, size checks against the memory layout |
| **Testing and tooling** | Host build, unit tests, Makefile targets, reproducible gallery script |
| **Teamwork** | Built in a pair with a clear split, see below |

## Getting started

**On a PC (no hardware needed):**

```bash
make test                                       # run the unit tests
make demo                                       # build ./host_demo
convert examples/cat.png -depth 8 RGB:in.rgb    # PNG -> raw RGB (870 x 566)
./host_demo in.rgb out.rgb 870 566 0 3 10       # width, height, then filter numbers
convert -size 870x566 -depth 8 RGB:out.rgb out.png
```

To rebuild the galleries: `python3 host-demo/make_gallery.py examples/cat.png out.png 300 filters`.

**On the DTEK-V board:** you need the `riscv32-unknown-elf-` GCC toolchain and the DTEK-V JTAG tools. Run `make`, then follow [docs/board-workflow.txt](docs/board-workflow.txt): upload → run → choose filters → download.

| Switch value | Filter | Switch value | Filter |
|---|---|---|---|
| 0 | Gaussian blur 3×3 | 6 | Grayscale emboss 5×5 |
| 1 | Sharpen 3×3 | 7 | Sobel 5×5 |
| 2 | Grayscale emboss 3×3 | 8 | Negative |
| 3 | Sobel 3×3 | 9 | Grayscale |
| 4 | Gaussian blur 5×5 | 10 | Threshold |
| 5 | Sharpen 5×5 | 11 | Automatic contrast |

## Project structure

| Path | Contents |
|---|---|
| `src/main.c` | Control loop, hardware I/O, buffer management, performance counters |
| `src/filters.c` | Convolution kernels and pixel transforms |
| `tests/` | Unit tests for the filters, run on a PC |
| `host-demo/` | PC version of the pipeline and the script that builds the galleries |
| `examples/` | The images we test with |
| `course-provided/` | Boot code, linker script, platform library and soft-float library (see `COPYING`) |
| `docs/` | Project report, board workflow and images |

## Background

This was our mini-project for **IS1200 Computer Hardware Engineering** at KTH Royal Institute of Technology (autumn 2026). I built it together with **[Ighor Halmenschlager Reis](https://github.com/Ighorreis97)**. I wrote most of the main program and the buffer-management system; Ighor focused on the filters, the filter combinations and the unit tests. We designed and tested it together. The board photos are from our test sessions, and the files in `course-provided/` belong to the course.

---
*Raghav Vijay · BSc Information and Communication Technology, KTH · [github.com/raghav-vjay](https://github.com/raghav-vjay)*
