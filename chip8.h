#ifndef CHIP8_H
#define CHIP8_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define START_ADDRESS 0x200
#define MEMORY_SIZE 4096
#define VIDEO_WIDTH 64
#define VIDEO_HEIGHT 32
#define FONTSET_SIZE 80
#define FONTSET_START_ADDRESS 0x50
#define FLAG_REG 0xF

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

typedef struct Chip8 Chip8;
typedef void (*Chip8Func)(Chip8 *chip);

struct Chip8 {
  u8 registers[16];                      // V0 to VF
  u8 memory[MEMORY_SIZE];                // 4KB of RAM
  u16 index;                             // Index register
  u16 pc;                                // Program Counter TODO init to 0x200
  u16 stack[16];                         // Stack for function calls
  u8 sp;                                 // Stack Pointer
  u8 delayTimer;                         // 60Hz Delay Timer
  u8 soundTimer;                         // 60Hz Sound Timer
  u8 keypad[16];                         // Input Keys
  u32 video[VIDEO_WIDTH * VIDEO_HEIGHT]; // Video Buffer
  u16 opcode;                            // Current operation code

  // Function pointer tables
  Chip8Func table[0xF + 1];
  Chip8Func table0[0xE + 1];
  Chip8Func table8[0xE + 1];
  Chip8Func tableE[0xE + 1];
  Chip8Func tableF[0x65 + 1];
};

void Chip8_Init(Chip8 *chip);
void Chip8_LoadRom(Chip8 *chip, const char *filename);
void Chip8_Cycle(Chip8 *chip);

#endif // CHIP8_H
