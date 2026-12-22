/*
** This test is AI generated and slightly human checked fed with the specifications and context
** I'm not an AI enthusiast or fan but i gotta admit it can sometime help.
** It can definetely help on boring or clear gard-railed tasks like making unit testing
** making tests don't require creativity or much thinking just knowing the context
** so yeah, forgive me
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>


#define CHIP8_IMPLEMENTATION
#include "../engine/chip8.h"


static void reset_chip(chip8 *chip) {
    assert(chip8_init(chip, 0x5A) == 0);
}


static void put_op(chip8 *chip, u16 op) {
    chip->ram[chip->pc]     = (u8)((op >> 8) & 0xFF);
    chip->ram[chip->pc + 1] = (u8)(op & 0xFF);
}


static void assert_vram_cleared(const chip8 *chip) {
    size_t i;

#if defined(CHIP8_1BPP)
    for (i = 0; i < CHIP8_VRAM_SIZE; i++) {
        assert(chip->vram[i] == 0x00);
    }

#elif defined(CHIP8_ARGB)
    for (i = 0; i < CHIP8_VRAM_SIZE; i += 4) {
        assert(chip->vram[i + 0] == 0xFF);
        assert(chip->vram[i + 1] == 0x00);
        assert(chip->vram[i + 2] == 0x00);
        assert(chip->vram[i + 3] == 0x00);
    }

#else /* Default RGBA */
    for (i = 0; i < CHIP8_VRAM_SIZE; i += 4) {
        assert(chip->vram[i + 0] == 0x00);
        assert(chip->vram[i + 1] == 0x00);
        assert(chip->vram[i + 2] == 0x00);
        assert(chip->vram[i + 3] == 0xFF);
    }
#endif
}


// Helper to check whether pixel (x, y) is ON (1) or OFF (0) across all VRAM modes
static int get_pixel(const chip8 *chip, u8 x, u8 y) {
    x &= 63;  // mod 64
    y &= 31;  // mod 31
    
#if defined(CHIP8_1BPP)
    u8 byte = chip->vram[(x / 8) + y * 8];
    return (byte >> (7 - (x & 7  /* mod 8 */))) & 1;

#elif defined(CHIP8_ARGB)
    size_t idx = (size_t)x * 4 + (size_t)y * 256;
    assert(chip->vram[idx + 0] == 0xFF);
    assert(chip->vram[idx + 1] == chip->vram[idx + 2]);
    assert(chip->vram[idx + 2] == chip->vram[idx + 3]);
    return chip->vram[idx + 1] == 0xFF ? 1 : 0;

#else /* RGBA */
    size_t idx = (size_t)x * 4 + (size_t)y * 256;
    assert(chip->vram[idx + 3] == 0xFF);
    assert(chip->vram[idx + 0] == chip->vram[idx + 1]);
    assert(chip->vram[idx + 1] == chip->vram[idx + 2]);
    return chip->vram[idx + 0] == 0xFF ? 1 : 0;
#endif
}


static void test_init(chip8 *chip) {
    size_t i;

    assert(chip8_init(NULL, 1) == -1);
    assert(chip8_init(chip, 0) == -1);

    assert(chip8_init(chip, 0x77) == 0);

    // check for the sprites and the zeroing of the VRAM and the rest of the RAM
    for (i = 0; i < 80; i++) {
        assert(chip->ram[i] == chip8_sprites[i]);
    }
    for (i = 80; i < CHIP8_RAM_SIZE; i++) {
        assert(chip->ram[i] == 0);
    }

    assert_vram_cleared(chip);

    // check for the stack and the registers
    for (i = 0; i < 16; i++) {
        assert(chip->v[i] == 0);
        assert(chip->stack[i] == 0);
    }

    assert(chip->pc == 0x200);
    assert(chip->sp == -1);
    assert(chip->rand == 0x77);
    assert(chip->dt == 0);
    assert(chip->st == 0);
    assert(chip->pressed_key == 0);
    assert(chip->waiting == 0);
}



static void test_load_rom(chip8 *chip) {
    // allocated a buffer on the heap cuz then it has some random garbage values
    int random = rand()%CHIP8_MAX_ROM_SIZE;
    chip8_string8_t garbage;
    garbage.data = (u8*)malloc(sizeof(u8)*(random));
    garbage.size = random;

    chip8_load_rom(chip,garbage);
    int i;
    for (i=0;i<random;i++){
    assert(garbage.data[i] == chip->ram[0x200 + i]);
    }

    garbage.size = CHIP8_MAX_ROM_SIZE + 1;
    assert(chip8_load_rom(chip, garbage) == -1);

    garbage.size = 0;
    assert(chip8_load_rom(chip, garbage) == 0);
    free(garbage.data);
}


static void test_vram_helpers(chip8 *chip) {
    u8 copy_buf[CHIP8_VRAM_SIZE];
    chip8_string8_t out;
    size_t i;

    reset_chip(chip);

    // Draw a single pixel at (0,0) and (63,31)
    chip->i = 0x300;
    chip->ram[0x300] = 0x80; /* MSB = 1 */
    chip->v[0] = 0;
    chip->v[1] = 0;
    put_op(chip, 0xD011);
    assert(chip8_run(chip) == 0);

    chip->v[0] = 63;
    chip->v[1] = 31;
    put_op(chip, 0xD011);
    assert(chip8_run(chip) == 0);

    /* chip8_copy_vram error branches */
    out.data = copy_buf;
    out.size = CHIP8_VRAM_SIZE;
    assert(chip8_copy_vram(NULL, &out) == -1);
    assert(chip8_copy_vram(chip, NULL) == -1);

    out.size = CHIP8_VRAM_SIZE - 1;
    assert(chip8_copy_vram(chip, &out) == -1);

    out.size = CHIP8_VRAM_SIZE;
    out.data = NULL;
    assert(chip8_copy_vram(chip, &out) == -1);

    // chip8_copy_vram valid path
    out.data = copy_buf;
    out.size = CHIP8_VRAM_SIZE;
    assert(chip8_copy_vram(chip, &out) == 0);
    for (i = 0; i < CHIP8_VRAM_SIZE; i++) {
        assert(copy_buf[i] == chip->vram[i]);
    }

#if defined(CHIP8_1BPP)
    /* chip8_unpack_1bpp_vram error branches */
    u8 *unpack_buf = (u8 *)malloc(CHIP8_VRAM_SIZE * 32);
    assert(unpack_buf != NULL);

    out.data = unpack_buf;
    out.size = CHIP8_VRAM_SIZE * 32;
    assert(chip8_unpack_1bpp_vram(NULL, &out,0) == -1);
    assert(chip8_unpack_1bpp_vram(chip, NULL,0) == -1);
    assert(chip8_unpack_1bpp_vram(chip, &out,2) == -1);

    out.size = CHIP8_VRAM_SIZE * 32 - 1;
    assert(chip8_unpack_1bpp_vram(chip, &out,0) == -1);

    out.size = CHIP8_VRAM_SIZE * 32;
    out.data = NULL;
    assert(chip8_unpack_1bpp_vram(chip, &out,0) == -1);

    /* Valid unpack path */
    out.data = unpack_buf;
    out.size = CHIP8_VRAM_SIZE * 32;
    assert(chip8_unpack_1bpp_vram(chip, &out,0) == 0);
    free(unpack_buf);
#endif
}

static void test_opcodes_0_to_7(chip8 *chip) {
    int k;

    assert(chip8_run(NULL) == -1);

    /* 00E0: CLS */
    reset_chip(chip);
    memset(chip->vram, 0x55, CHIP8_VRAM_SIZE);
    put_op(chip, 0x00E0);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x202);
    assert_vram_cleared(chip);

    /* 00EE: RET (underflow branch & valid branch) */
    reset_chip(chip);
    put_op(chip, 0x00EE);
    assert(chip8_run(chip) == -1); /* sp == -1 underflow */

    chip->pc = 0x200;
    chip->sp = 0;
    chip->stack[0] = 0x456;
    put_op(chip, 0x00EE);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x456);
    assert(chip->sp == -1);

    /* 0nnn: SYS addr (ignored / no-op, advances PC by 2) */
    reset_chip(chip);
    put_op(chip, 0x0123);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x202);

    /* 1nnn: JP addr */
    reset_chip(chip);
    put_op(chip, 0x1ABC);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0xABC);

    /* 2nnn: CALL addr (valid & stack overflow branch) */
    reset_chip(chip);
    put_op(chip, 0x2345);
    assert(chip8_run(chip) == 0);
    assert(chip->sp == 0);
    assert(chip->stack[0] == 0x202);
    assert(chip->pc == 0x345);

    /* Fill stack up to sp == 15 then trigger overflow */
    reset_chip(chip);
    for (k = 0; k < 16; k++) {
        chip->pc = (u16)(0x200 + k * 2);
        put_op(chip, 0x2300);
        assert(chip8_run(chip) == 0);
        assert(chip->sp == k);
    }
    put_op(chip, 0x2300);
    assert(chip8_run(chip) == -1); /* sp >= 15 overflow */

    /* 3xkk: SE Vx, byte (equal & not equal) */
    reset_chip(chip);
    chip->v[4] = 0x42;
    put_op(chip, 0x3442);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x204);

    reset_chip(chip);
    chip->v[4] = 0x41;
    put_op(chip, 0x3442);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x202);

    /* 4xkk: SNE Vx, byte (not equal & equal) */
    reset_chip(chip);
    chip->v[4] = 0x41;
    put_op(chip, 0x4442);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x204);

    reset_chip(chip);
    chip->v[4] = 0x42;
    put_op(chip, 0x4442);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x202);

    /* 5xy0: SE Vx, Vy (equal, not equal, invalid d != 0) */
    reset_chip(chip);
    chip->v[2] = 0x99;
    chip->v[3] = 0x99;
    put_op(chip, 0x5230);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x204);

    reset_chip(chip);
    chip->v[2] = 0x99;
    chip->v[3] = 0x98;
    put_op(chip, 0x5230);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x202);

    reset_chip(chip);
    put_op(chip, 0x5231);
    assert(chip8_run(chip) == -1);

    /* 6xkk: LD Vx, byte */
    reset_chip(chip);
    put_op(chip, 0x6A7F);
    assert(chip8_run(chip) == 0);
    assert(chip->v[0xA] == 0x7F);

    /* 7xkk: ADD Vx, byte (including 8-bit wrap without touching VF) */
    reset_chip(chip);
    chip->v[5] = 0xFE;
    chip->v[0xF] = 0xAA;
    put_op(chip, 0x7505);
    assert(chip8_run(chip) == 0);
    assert(chip->v[5] == 0x03);
    assert(chip->v[0xF] == 0xAA);
}

static void test_opcodes_8_to_C(chip8 *chip) {
    /* 8xy0: LD Vx, Vy */
    reset_chip(chip);
    chip->v[1] = 0x11;
    chip->v[2] = 0x22;
    chip->v[0xF] = 0x77;
    put_op(chip, 0x8120);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 0x22 && chip->v[2] == 0x22);

    /* 8xy1 (OR), 8xy2 (AND), 8xy3 (XOR) - Legacy resets VF=0, Modern preserves VF */
    reset_chip(chip);
    chip->v[1] = 0x0A;
    chip->v[2] = 0x05;
    chip->v[0xF] = 1;
    put_op(chip, 0x8121);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 0x0F);
#if defined(CHIP8_LEGACY)
    assert(chip->v[0xF] == 0);
#endif

    reset_chip(chip);
    chip->v[1] = 0x0A;
    chip->v[2] = 0x03;
    chip->v[0xF] = 1;
    put_op(chip, 0x8122);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 0x02);
#if defined(CHIP8_LEGACY)
    assert(chip->v[0xF] == 0);
#endif

    reset_chip(chip);
    chip->v[1] = 0x0A;
    chip->v[2] = 0x03;
    chip->v[0xF] = 1;
    put_op(chip, 0x8123);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 0x09);
#if defined(CHIP8_LEGACY)
    assert(chip->v[0xF] == 0);
#endif

    /* 8xy4: ADD Vx, Vy (no carry & carry, plus VF as operand edge case) */
    reset_chip(chip);
    chip->v[1] = 100;
    chip->v[2] = 50;
    put_op(chip, 0x8124);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 150 && chip->v[0xF] == 0);

    reset_chip(chip);
    chip->v[1] = 200;
    chip->v[2] = 100;
    put_op(chip, 0x8124);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 44 && chip->v[0xF] == 1);

    /* 8xy5: SUB Vx, Vy (Vx >= Vy -> VF=1; Vx < Vy -> VF=0) */
    reset_chip(chip);
    chip->v[1] = 50;
    chip->v[2] = 50;
    put_op(chip, 0x8125);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 0 && chip->v[0xF] == 1);

    reset_chip(chip);
    chip->v[1] = 10;
    chip->v[2] = 20;
    put_op(chip, 0x8125);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 0xF6 && chip->v[0xF] == 0);

    /* 8xy6: SHR (Legacy shifts Vy into Vx; Modern shifts Vx in place) */
    reset_chip(chip);
    chip->v[1] = 0x04; /* LSB = 0 */
    chip->v[2] = 0x07; /* LSB = 1 */
    put_op(chip, 0x8126);
    assert(chip8_run(chip) == 0);
#if defined(CHIP8_LEGACY)
    assert(chip->v[1] == 0x03 && chip->v[0xF] == 1);
#else
    assert(chip->v[1] == 0x02 && chip->v[0xF] == 0);
#endif

    reset_chip(chip);
    chip->v[1] = 0x05; /* LSB = 1 */
    chip->v[2] = 0x08; /* LSB = 0 */
    put_op(chip, 0x8126);
    assert(chip8_run(chip) == 0);
#if defined(CHIP8_LEGACY)
    assert(chip->v[1] == 0x04 && chip->v[0xF] == 0);
#else
    assert(chip->v[1] == 0x02 && chip->v[0xF] == 1);
#endif

    /* 8xy7: SUBN Vx, Vy (Vy >= Vx -> VF=1; Vy < Vx -> VF=0) */
    reset_chip(chip);
    chip->v[1] = 20;
    chip->v[2] = 20;
    put_op(chip, 0x8127);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 0 && chip->v[0xF] == 1);

    reset_chip(chip);
    chip->v[1] = 30;
    chip->v[2] = 10;
    put_op(chip, 0x8127);
    assert(chip8_run(chip) == 0);
    assert(chip->v[1] == 0xEC && chip->v[0xF] == 0);

    /* 8xyE: SHL (Legacy shifts Vy into Vx; Modern shifts Vx in place) */
    reset_chip(chip);
    chip->v[1] = 0x40; /* MSB = 0 */
    chip->v[2] = 0x81; /* MSB = 1 */
    put_op(chip, 0x812E);
    assert(chip8_run(chip) == 0);
#if defined(CHIP8_LEGACY)
    assert(chip->v[1] == 0x02 && chip->v[0xF] == 1);
#else
    assert(chip->v[1] == 0x80 && chip->v[0xF] == 0);
#endif

    reset_chip(chip);
    chip->v[1] = 0x81; /* MSB = 1 */
    chip->v[2] = 0x40; /* MSB = 0 */
    put_op(chip, 0x812E);
    assert(chip8_run(chip) == 0);
#if defined(CHIP8_LEGACY)
    assert(chip->v[1] == 0x80 && chip->v[0xF] == 0);
#else
    assert(chip->v[1] == 0x02 && chip->v[0xF] == 1);
#endif

    /* 8xy? invalid sub-opcode */
    reset_chip(chip);
    put_op(chip, 0x8129);
    assert(chip8_run(chip) == -1);

    /* 9xy0: SNE Vx, Vy (not equal, equal, invalid d != 0) */
    reset_chip(chip);
    chip->v[1] = 0x10;
    chip->v[2] = 0x20;
    put_op(chip, 0x9120);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x204);

    reset_chip(chip);
    chip->v[1] = 0x10;
    chip->v[2] = 0x10;
    put_op(chip, 0x9120);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x202);

    reset_chip(chip);
    put_op(chip, 0x912F);
    assert(chip8_run(chip) == -1);

    /* Annn: LD I, addr */
    reset_chip(chip);
    put_op(chip, 0xA456);
    assert(chip8_run(chip) == 0);
    assert(chip->i == 0x456);

    /* Bnnn: JP V0, addr (Legacy uses V0; Modern uses Vx) */
    reset_chip(chip);
    chip->v[0] = 0x10;
    chip->v[3] = 0x25;
    put_op(chip, 0xB300);
    assert(chip8_run(chip) == 0);
#if defined(CHIP8_LEGACY)
    assert(chip->pc == 0x310);
#else
    assert(chip->pc == 0x325);
#endif

    /* Cxkk: RND Vx, byte (masking + PRNG seed 0 fallback branch) */
    reset_chip(chip);
    chip->v[2] = 0xFF;
    put_op(chip, 0xC200);
    assert(chip8_run(chip) == 0);
    assert(chip->v[2] == 0x00);

    reset_chip(chip);
    chip->rand = 0; /* exercises `if (seed == 0)` branch in chip8_random_byte */
    put_op(chip, 0xC20F);
    assert(chip8_run(chip) == 0);
    assert((chip->v[2] & 0xF0) == 0);
    assert(chip->rand != 0);
}

static void test_opcodes_D_to_F(chip8 *chip) {
    int k;

    /* Dxyn: DRW (aligned, unaligned shift > 0, wrapping, collision & erase, n=0) */
    reset_chip(chip);
    chip->i = 0x400;
    chip->ram[0x400] = 0xFF;
    chip->ram[0x401] = 0x81;
    chip->v[0] = 8;  /* byte-aligned x (shift == 0 in 1bpp) */
    chip->v[1] = 10;
    chip->v[0xF] = 1;
    put_op(chip, 0xD012);
    assert(chip8_run(chip) == 0);
    assert(chip->v[0xF] == 0);
    for (k = 0; k < 8; k++) {
        assert(get_pixel(chip, (u8)(8 + k), 10) == 1);
    }
    assert(get_pixel(chip, 8, 11) == 1);
    assert(get_pixel(chip, 9, 11) == 0);
    assert(get_pixel(chip, 15, 11) == 1);

    /* Redraw same sprite -> XOR erases all pixels and sets VF = 1 */
    put_op(chip, 0xD012);
    assert(chip8_run(chip) == 0);
    assert(chip->v[0xF] == 1);
    for (k = 0; k < 8; k++) {
        assert(get_pixel(chip, (u8)(8 + k), 10) == 0);
        assert(get_pixel(chip, (u8)(8 + k), 11) == 0);
    }

    /* Unaligned + screen wrap around X=63->0 and Y=31->0 */
    reset_chip(chip);
    chip->i = 0x400;
    chip->ram[0x400] = 0x81; /* leftmost and rightmost bits */
    chip->ram[0x401] = 0x81;
    chip->v[0] = 60; /* bits at 60..63 and wraps to 0..3 (shift == 4 in 1bpp) */
    chip->v[1] = 31; /* row 31 and wraps to row 0 */
    put_op(chip, 0xD012);
    assert(chip8_run(chip) == 0);
    assert(chip->v[0xF] == 0);
    assert(get_pixel(chip, 60, 31) == 1);
    assert(get_pixel(chip, 3,  31) == 1);
    assert(get_pixel(chip, 60, 0)  == 1);
    assert(get_pixel(chip, 3,  0)  == 1);

    /* Dxyn with n == 0 draws nothing and clears VF */
    chip->v[0xF] = 1;
    put_op(chip, 0xD010);
    assert(chip8_run(chip) == 0);
    assert(chip->v[0xF] == 0);

    /* Ex9E: SKP Vx (pressed vs not pressed) */
    reset_chip(chip);
    chip->v[3] = 0xA;
    chip->key = (u16)(1u << 0xA);
    put_op(chip, 0xE39E);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x204);

    reset_chip(chip);
    chip->v[3] = 0xA;
    chip->key = (u16)(1u << 0x5);
    put_op(chip, 0xE39E);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x202);

    /* ExA1: SKNP Vx (not pressed vs pressed) */
    reset_chip(chip);
    chip->v[3] = 0xA;
    chip->key = 0;
    put_op(chip, 0xE3A1);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x204);

    reset_chip(chip);
    chip->v[3] = 0xA;
    chip->key = (u16)(1u << 0xA);
    put_op(chip, 0xE3A1);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x202);

    /* Ex?? invalid sub-opcode */
    reset_chip(chip);
    put_op(chip, 0xE300);
    assert(chip8_run(chip) == -1);

    /* Fx07: LD Vx, DT */
    reset_chip(chip);
    chip->dt = 0x3C;
    put_op(chip, 0xF407);
    assert(chip8_run(chip) == 0);
    assert(chip->v[4] == 0x3C);

    /* Fx0A: LD Vx, K (full blocking state machine: no key -> press -> hold -> release) */
    reset_chip(chip);
    put_op(chip, 0xF50A);

    /* Step 1: No key pressed -> PC blocks at 0x200, waiting == 0 */
    chip->key = 0;
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x200 && chip->waiting == 0);

    /* Step 2: Key 0xC pressed -> latches pressed_key = 0xC, waiting = 1, still blocks */
    chip->key = (u16)(1u << 0xC);
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x200 && chip->waiting == 1 && chip->pressed_key == 0xC);

    /* Step 3: Key still held down -> keeps blocking at 0x200 */
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x200 && chip->waiting == 1);

    /* Step 4: Key released -> stores 0xC in V5, waiting = 0, PC advances to 0x202 */
    chip->key = 0;
    assert(chip8_run(chip) == 0);
    assert(chip->pc == 0x202 && chip->waiting == 0 && chip->v[5] == 0xC);

    /* Fx15: LD DT, Vx */
    reset_chip(chip);
    chip->v[6] = 0x2A;
    put_op(chip, 0xF615);
    assert(chip8_run(chip) == 0);
    assert(chip->dt == 0x2A);

    /* Fx18: LD ST, Vx */
    reset_chip(chip);
    chip->v[6] = 0x1F;
    put_op(chip, 0xF618);
    assert(chip8_run(chip) == 0);
    assert(chip->st == 0x1F);

    /* Fx1E: ADD I, Vx */
    reset_chip(chip);
    chip->i = 0x300;
    chip->v[6] = 0x25;
    put_op(chip, 0xF61E);
    assert(chip8_run(chip) == 0);
    assert(chip->i == 0x325);

    /* Fx29: LD F, Vx */
    reset_chip(chip);
    chip->v[6] = 0x0A;
    put_op(chip, 0xF629);
    assert(chip8_run(chip) == 0);
    assert(chip->i == 0x0A * 5);

    /* Fx33: LD B, Vx (BCD for 0, <100, and >=100 to hit all division/loop paths) */
    reset_chip(chip);
    chip->i = 0x400;
    chip->v[6] = 234;
    put_op(chip, 0xF633);
    assert(chip8_run(chip) == 0);
    assert(chip->ram[0x400] == 2 && chip->ram[0x401] == 3 && chip->ram[0x402] == 4);

    reset_chip(chip);
    chip->i = 0x400;
    chip->v[6] = 0;
    put_op(chip, 0xF633);
    assert(chip8_run(chip) == 0);
    assert(chip->ram[0x400] == 0 && chip->ram[0x401] == 0 && chip->ram[0x402] == 0);

    /* Fx55: LD [I], Vx (valid, Legacy vs Modern I update, out-of-bounds error) */
    reset_chip(chip);
    chip->i = 0x500;
    for (k = 0; k <= 5; k++) chip->v[k] = (u8)(0x10 + k);
    put_op(chip, 0xF555);
    assert(chip8_run(chip) == 0);
    for (k = 0; k <= 5; k++) {
        assert(chip->ram[0x500 + k] == (u8)(0x10 + k));
    }
#if defined(CHIP8_LEGACY)
    assert(chip->i == 0x500 + 5 + 1);
#else
    assert(chip->i == 0x500);
#endif

    reset_chip(chip);
    chip->i = CHIP8_RAM_SIZE - 2;
    put_op(chip, 0xF255); /* a + b == CHIP8_RAM_SIZE -> out of bounds */
    assert(chip8_run(chip) == -1);

    /* Fx65: LD Vx, [I] (valid, Legacy vs Modern I update, out-of-bounds error) */
    reset_chip(chip);
    chip->i = 0x600;
    for (k = 0; k <= 7; k++) chip->ram[0x600 + k] = (u8)(0xA0 + k);
    put_op(chip, 0xF765);
    assert(chip8_run(chip) == 0);
    for (k = 0; k <= 7; k++) {
        assert(chip->v[k] == (u8)(0xA0 + k));
    }
#if defined(CHIP8_LEGACY)
    assert(chip->i == 0x600 + 7 + 1);
#else
    assert(chip->i == 0x600);
#endif

    reset_chip(chip);
    chip->i = CHIP8_RAM_SIZE - 1;
    put_op(chip, 0xF165); /* a + b == CHIP8_RAM_SIZE -> out of bounds */
    assert(chip8_run(chip) == -1);

    /* Fx?? invalid sub-opcode */
    reset_chip(chip);
    put_op(chip, 0xF0FF);
    assert(chip8_run(chip) == -1);
}

int main(void) {
    chip8 *chip = (chip8 *)malloc(sizeof(chip8));
    assert(chip != NULL);

    test_init(chip);
    printf("[PASS] chip8_init\n");

    test_load_rom(chip);
    printf("[PASS] chip8_load_rom\n");

    test_vram_helpers(chip);
    printf("[PASS] vram helpers\n");

    test_opcodes_0_to_7(chip);
    printf("[PASS] opcodes 0..7\n");

    test_opcodes_8_to_C(chip);
    printf("[PASS] opcodes 8..C\n");

    test_opcodes_D_to_F(chip);
    printf("[PASS] opcodes D..F\n");

    free(chip);
    printf("All CHIP-8 tests passed!\n");
    return 0;
}
