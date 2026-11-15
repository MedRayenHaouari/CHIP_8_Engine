#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include "../include/my_types.h"
#include "../include/my_symbols.h"
#include "../include/my_colors.h"

#define CHIP8_IMPLEMENTATION
#include "../core/chip8.h"


void test_init(chip8 *chip){
  assert("rand = 0 in init" && chip8_init(chip,0));
  assert("chip = NULL in init" && chip8_init(NULL,1));

  srand(time(NULL));
  assert(chip8_init(chip,(rand()%255 + 1)&0xFF) == 0);
  
  // checking RAM resetting
  int i;

  for (i=0;i<80;i++){
    assert(chip->ram[i] == chip8_sprites[i]);
  }
  for (i=80;i<CHIP8_RAM_SIZE;i++){
    assert(chip->ram[i] == 0);
  }
  
  // checking VRAM resetting
  #if defined(CHIP8_ARGB)
  for (i=0;i<CHIP8_VRAM_SIZE;i=i+4){
    chip->vram[i] -= 0xFF;
  }
  for (i=0;i<CHIP8_VRAM_SIZE;i++){
    assert(chip->vram[i] == 0);
  }
  #elif defined(CHIP8_1BPP)
  for (i=0;i<CHIP8_VRAM_SIZE;i++){
    assert(chip->vram[i] == 0);
  }
  #else
  for (i=3;i<CHIP8_VRAM_SIZE;i=i+4){
    chip->vram[i] -= 0xFF;
  }
  for (i=0;i<CHIP8_VRAM_SIZE;i++){
    assert(chip->vram[i] == 0);
  }
  #endif

  //checking registers
  for (i=0;i<16;i++){
    assert(chip->v[i] == 0);
  }

  // checking the stack
  for (i=0;i<16;i++){
    assert(chip->stack[i] == (u32)0);
  }
  
  // checking to other variables
  assert(chip->pc == 0x200);
  assert(chip->sp == -1);
  assert(chip->rand != 0);
  assert((chip->dt)*(chip->st)*(chip->pressed_key)*(chip->waiting) == 0);
}


void test_load(chip8 *chip){
  int random = rand()%3500;
  chip8_string8_t garbage;
  garbage.data = (u8*)malloc(sizeof(u8)*(random));
  garbage.size = random;
  
  chip8_load_rom(chip,garbage);
  int i;
  for (i=0;i<random;i++){
    assert(garbage.data[i] == chip->ram[0x200 + i]);
  }
  free(garbage.data);
}


void test_run(chip8 *chip){
  chip8_init(chip,(rand())%256 + 1);
  int i;
    
  assert("chip == NULL in run" && chip8_run(NULL));

  // label_0
  chip->ram[chip->pc++] = 0x00;
  chip->ram[chip->pc++] = 0xE0;
  chip8_run(chip);
  #if defined(CHIP8_ARGB)
  for (i=0;i<CHIP8_VRAM_SIZE;i=i+4){
    chip->vram[i] -= 0xFF;
  }
  for (i=0;i<CHIP8_VRAM_SIZE;i++){
    assert(chip->vram[i] == 0);
  }
  #elif defined(CHIP8_1BPP)
  for (i=0;i<CHIP8_VRAM_SIZE;i++){
    assert(chip->vram[i] == 0);
  }
  #else
  for (i=3;i<CHIP8_VRAM_SIZE;i=i+4){
    chip->vram[i] -= 0xFF;
  }
  for (i=0;i<CHIP8_VRAM_SIZE;i++){
    assert(chip->vram[i] == 0);
  }
  #endif

  chip->sp ++;
  chip->stack[chip->sp] = 0xF0F0; // for example
  chip->ram[chip->pc++] = 0x00;
  chip->ram[chip->pc++] = 0xEE;
  chip8_run(chip);
  assert((chip->pc == 0xF0F0) && (chip->sp == -1));

  chip->pc = 0x200;

  // label_1
  chip->ram[chip->pc++] = 0x1A; // for example
  chip->ram[chip->pc++] = 0xBC; // for example
  chip8_run(chip);
  assert(chip->pc == 0xABC);

  chip->pc = 0x200;

  //label_2
  chip->ram[chip->pc++] = 0x2A; // for example
  chip->ram[chip->pc++] = 0xBC; // for example
  chip8_run(chip);
  assert((chip->stack[chip->sp] == 0x200) && (chip->pc == 0xABC));

  chip->pc = 0x200;

  // label_3
  chip->ram[chip->pc++] = 0x31; // for example
  chip->ram[chip->pc++] = 0xAA; // for example
  chip->v[1] = 0xAA;
  chip8_run(chip);
  assert(chip->pc == 0x204);

  chip->pc = 0x200;
  
  chip->ram[chip->pc++] = 0x31; // for example
  chip->ram[chip->pc++] = 0xA0; // for example
  chip->v[1] = 0xAA;
  chip8_run(chip);
  assert(chip->pc == 0x202);

  chip->pc = 0x200;

  // label_4
  chip->ram[chip->pc++] = 0x41; // for example
  chip->ram[chip->pc++] = 0xAA; // for example
  chip->v[1] = 0xAA;
  chip8_run(chip);
  assert(chip->pc == 0x202);

  chip->pc = 0x200;
  
  chip->ram[chip->pc++] = 0x41; // for example
  chip->ram[chip->pc++] = 0xA0; // for example
  chip->v[1] = 0xAA;
  chip8_run(chip);
  assert(chip->pc == 0x204);

  chip->pc = 0x200;
  
  // label_5
  chip->ram[chip->pc++] = 0x51; // for example
  chip->ram[chip->pc++] = 0xA0; // for example
  chip->v[1] = 0xBB;
  chip->v[0xA] = 0xBB;
  chip8_run(chip);
  assert(chip->pc == 0x204);

  chip->pc = 0x200;
  
  chip->ram[chip->pc++] = 0x51; // for example
  chip->ram[chip->pc++] = 0xA0; // for example
  chip->v[1] = 0xBB;
  chip->v[0xA] = 0xCC;
  chip8_run(chip);
  assert(chip->pc == 0x202);

  chip->pc = 0x200;

  // label_6
  chip->v[3] = 0;
  chip->ram[chip->pc++] = 0x63;
  chip->ram[chip->pc++] = 0x33;
  chip8_run(chip);
  assert(chip->v[3] == 0x33);

  chip->pc = 0x200;

  // label_7
  chip->v[3] = 10;
  chip->ram[chip->pc++] = 0x73;
  chip->ram[chip->pc++] = 0x33;
  chip8_run(chip);
  assert(chip->v[3] == 43);

  chip->pc = 0x200;

  // label_8
  chip->v[1]=1;
  chip->v[2]=2;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x20;
  chip8_run(chip);
  assert((chip->v[1] == 2) && (chip->v[2] == 2));

  chip->v[1]=0xA;
  chip->v[2]=0x7;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x21;
  chip8_run(chip);
  assert((chip->v[1] == 0xFF) && (chip->v[2] == 0x7));

  chip->v[1]=0xA;
  chip->v[2]=0x7;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x22;
  chip8_run(chip);
  assert((chip->v[1] == 0) && (chip->v[2] == 0x7));

  chip->v[1]=0b0101;
  chip->v[2]=0b0011;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x23;
  chip8_run(chip);
  assert((chip->v[1] == 0b0110) && (chip->v[2] == 0b0011));
  
  chip->v[1]= 1;
  chip->v[2]= 1;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x24;
  chip8_run(chip);
  assert((chip->v[1] == 2) && (chip->v[2] == 1) && (chip->v[0xF] == 0));
  chip->v[1]=0x80;
  chip->v[2]=0X80;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x24;
  chip8_run(chip);
  assert((chip->v[1] == 0) && (chip->v[2] == 0x80) && (chip->v[0xF] == 1));
  
  chip->v[1]= 2;
  chip->v[2]= 1;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x25;
  chip8_run(chip);
  assert((chip->v[1] == 1) && (chip->v[2] == 1) && (chip->v[0xF] == 0));
  chip->v[1]= 1;
  chip->v[2]= 2;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x25;
  chip8_run(chip);
  assert((chip->v[1] == 0xFF /* (= -1) */) && (chip->v[2] == 2) && (chip->v[0xF] == 1));

  chip->v[1]= 0b10;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x06;
  chip8_run(chip);
  assert((chip->v[1] == 1) && (chip->v[0xF] == 0));
  chip->v[1]= 0b11;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x06;
  chip8_run(chip);
  assert((chip->v[1] == 1) && (chip->v[0xF] == 1));
  
  chip->v[1]= 2;
  chip->v[2]= 1;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x27;
  chip8_run(chip);
  assert((chip->v[1] == 0xFF /* (= -1) */) && (chip->v[2] == 1) && (chip->v[0xF] == 1));
  chip->v[1]= 1;
  chip->v[2]= 2;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x27;
  chip8_run(chip);
  assert((chip->v[1] == 1) && (chip->v[2] == 2) && (chip->v[0xF] == 0));
  
  chip->v[1]= 0b10;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x0E;
  chip8_run(chip);
  assert((chip->v[1] == 0b100) && (chip->v[0xF] == 0));
  chip->v[1]= 0b10000010;
  chip->ram[chip->pc++] = 0x81;
  chip->ram[chip->pc++] = 0x0E;
  chip8_run(chip);
  assert((chip->v[1] == 0b100) && (chip->v[0xF] == 1));

  chip->pc = 0x200;
  
  // label_9
  chip->ram[chip->pc++] = 0x91; // for example
  chip->ram[chip->pc++] = 0x20; // for example
  chip->v[1] = 0xBB;
  chip->v[2] = 0xBB;
  chip8_run(chip);
  assert(chip->pc == 0x202);

  chip->pc = 0x200;
  
  chip->ram[chip->pc++] = 0x91; // for example
  chip->ram[chip->pc++] = 0x20; // for example
  chip->v[1] = 0xBB;
  chip->v[2] = 0xCC;
  chip8_run(chip);
  assert(chip->pc == 0x204);

  chip->pc = 0x200;

  // label_A
  chip->ram[chip->pc++] = 0xA1; // for example
  chip->ram[chip->pc++] = 0x23; // for example
  chip8_run(chip);
  assert(chip->i == 0x123);

  chip->pc = 0x200;

  // label_B
  chip->ram[chip->pc++] = 0xB1; // for example
  chip->ram[chip->pc++] = 0x23; // for example
  chip->v[1] = 0x21;
  chip8_run(chip);
  assert(chip->pc == 0x144);

  chip->pc = 0x200;

  // label_C
  // NOTE: i don't know how to test this
  chip->ram[chip->pc++] = 0xC0; // for example
  chip->ram[chip->pc++] = 0x00; // for example
  chip->v[0] = 5;
  chip8_run(chip);
  assert(chip->v[0] == 0);

  chip->pc = 0x200;

  // label_D
  int mem_location = 0x500; // for example
  chip->i = mem_location;
  chip->v[0] = 16;
  chip->v[1] = 10;
  chip->v[0xF] = 0xFF; // i did initialized the chip before so vram = {0}
  chip->ram[mem_location] = 0xFF;
  chip->ram[mem_location+1] = 0xFF;
  chip->ram[chip->pc++] = 0xD0;
  chip->ram[chip->pc++] = 0x12;
  chip8_run(chip);
  #if defined(CHIP8_1BPP)
  assert(chip->vram[16/8 + 10*8] == 0xFF && chip->vram[16/8 + 11*8] == 0xFF);
  #else
  assert(chip->vram[(16+2)*4 + 10*64*4] == 0xFF); // gotta cover more in this test but maybe for a next time
  #endif
  assert(chip->v[0xF] == 0);
  // now we will redo the same thing i we should get all zeros and vf = 1 (collision detected)
  chip->ram[chip->pc++] = 0xD0;
  chip->ram[chip->pc++] = 0x12;
  chip8_run(chip);
  #if defined(CHIP8_1BPP)
  assert(chip->vram[16/8 + 10*8] == 0x0 && chip->vram[16/8 + 11*8] == 0);
  #else
  assert(chip->vram[(16+2)*4 + 10*64*4] == 0); // gotta cover more in this test but maybe for a next time
  #endif
  assert(chip->v[0xF] == 1);

  // label_E
  /* ******* to be continued this is so unproductive ******* */
}


int main(){
  chip8 *chip = (chip8*)malloc(sizeof(chip8));

  test_init(chip);
  printf("(" COLOR_GREEN SYM_CHECK COLOR_RESET "): 'chip8_init' function passed the test successfully!\n");

  test_load(chip);
  printf("(" COLOR_GREEN SYM_CHECK COLOR_RESET "): 'chip8_load_rom' function passed the test successfully!\n");

  test_run(chip);
  printf("(" COLOR_GREEN SYM_CHECK COLOR_RESET "): 'chip8_run' function passed the test successfully!\n");

  /* ******* to continue ***********/

  free(chip);
}
