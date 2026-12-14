# CHIP-8-ENGINE

[![](https://chip-8.vercel.app/og_image.png)](https://en.wikipedia.org/wiki/CHIP-8)
A zero-dependency, single-header (`stb`-style) CHIP-8 engine written in pure C.

---

## Features

* **Header-Only (`stb`-style):** Easy integration into any project with a single `#include`.
* **Zero Dependencies:** Completely independent of external runtime libraries.
* **Dual Architecture Support:** Toggle between legacy (Cosmac VIP) and modern CHIP-8 instruction behaviors via compile-time flags.
* **Flexible Display Pipelines:** 
  * Default 32-bit RGBA / ARGB framebuffers.
  * **1BPP Mode (`CHIP8_1BPP`):** Ultra-lightweight 256-byte VRAM layout.
* **Embedded-Optimized:** 
  * `CHIP8_FORCE_ALIGNEMENT` for strict memory alignment architectures (ARM, RISC-V).
  * `CHIP8_NO_DIVISION` path for processors lacking hardware division support.

---

## Download

* **To download the engine header file directly:**
```bash
wget https://raw.githubusercontent.com/MedRayenHaouari/CHIP-8-ENGINE/main/core/chip8.h
```

* **To clone the whole repo:**
```bash
git clone https://github.com/MedRayenHaouari/CHIP-8-ENGINE.git
```
You can then run the test using this command: `bash test.sh`

---

## Compilation Flags

NOTE: without any flag, you'll end up with the default modern chip8 without function definition, without granted alignement and RGBA8888 VRAM.

| Flag | Description |
| :--- | :--- |
| `#define CHIP8_LEGACY` | Emulates original COSMAC VIP behavior. |
| `#define CHIP8_IMPLEMENTATION` | Adds functions' definition. |
| `#define CHIP8_1BPP` | Shrinks VRAM down to 256 bytes rather than 8192 bytes, a bit for every pixel. |
| `#define CHIP8_ARGB` | Configures 32-bit color output to ARGB8888 order instead of the default RGBA. |
| `#define CHIP8_FORCE_ALIGNEMENT` | Aligns internal CHIP 8 buffers for strict architectures (ARM ...). |
| `#define CHIP8_NO_DIVISION` | Uses subtraction loops instead of division instructions for architectures with no division. |

## Shipped Functions

Check the `chip8.h` file for more discription.
