#include "chip8.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

u8 randByte() { return rand() % 256; }

void Chip8_LoadRom(Chip8 *chip, const char *filename) {
  FILE *file = fopen(filename, "rb");

  if (file != NULL) {
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (size > MEMORY_SIZE - START_ADDRESS) {
      fprintf(stderr, "ROM is too big for CHIP-8 Memory\n");
      fclose(file);
      return;
    }

    size_t bytesRead = fread(&chip->memory[START_ADDRESS], 1, size, file);
    if (bytesRead != (size_t)size) {
      fprintf(stderr, "Error reading ROM data\n");
    }

    fclose(file);
  }
}

void Chip8_Table0(Chip8 *chip) { chip->table0[chip->opcode & 0x000Fu](chip); }
void Chip8_Table8(Chip8 *chip) { chip->table8[chip->opcode & 0x000Fu](chip); }
void Chip8_TableE(Chip8 *chip) { chip->tableE[chip->opcode & 0x000Fu](chip); }
void Chip8_TableF(Chip8 *chip) { chip->tableF[chip->opcode & 0x00FFu](chip); }
void Chip8_OP_NULL() {};

// Clear the display.
void Chip8_OP_00E0(Chip8 *chip) { memset(chip->video, 0, sizeof(chip->video)); }

// Return from a subroutine.
void Chip8_OP_00EE(Chip8 *chip) {
  --chip->sp;
  chip->pc = chip->stack[chip->sp];
}

// Jump to location nnn.
// The interpreter sets the program counter to nnn.
void Chip8_OP_1nnn(Chip8 *chip) {
  u16 address = chip->opcode & 0x0FFFu;

  chip->pc = address;
}

// Call subroutine at nnn.
void Chip8_OP_2nnn(Chip8 *chip) {
  uint16_t address = chip->opcode & 0x0FFFu;
  chip->stack[chip->sp++] = chip->pc;

  chip->pc = address;
}

// Skip next instruction if Vx = kk.
void Chip8_OP_3xkk(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 byte = chip->opcode & 0x00FFu;

  if (chip->registers[Vx] == byte) {
    chip->pc += 2;
  }
}

// Skip next instruction if Vx != kk.
void Chip8_OP_4xkk(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 byte = chip->opcode & 0x00FFu;

  if (chip->registers[Vx] != byte) {
    chip->pc += 2;
  }
}

// Skip next instruction if Vx = Vy.
void Chip8_OP_5xy0(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;

  if (chip->registers[Vx] == chip->registers[Vy]) {
    chip->pc += 2;
  }
}

// Set Vx = kk.
void Chip8_OP_6xkk(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 byte = chip->opcode & 0x00FFu;

  chip->registers[Vx] = byte;
}

// Set Vx = Vx + kk.
void Chip8_OP_7xkk(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 byte = chip->opcode & 0x00FFu;

  chip->registers[Vx] += byte;
}

// Set Vx = Vy.
void Chip8_OP_8xy0(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;

  chip->registers[Vx] = chip->registers[Vy];
}

// Set Vx = Vx OR Vy.
void Chip8_OP_8xy1(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;

  chip->registers[Vx] |= chip->registers[Vy];
}

// Set Vx = Vx AND Vy.
void Chip8_OP_8xy2(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;

  chip->registers[Vx] &= chip->registers[Vy];
}

// Set Vx = Vx XOR Vy.
void Chip8_OP_8xy3(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;

  chip->registers[Vx] ^= chip->registers[Vy];
}

// Set Vx = Vx + Vy, set VF = carry.
// The values of Vx and Vy are added together. If the result is greater than 8
// bits (i.e., > 255,) VF is set to 1, otherwise 0. Only the lowest 8 bits of
// the result are kept, and stored in Vx.
void Chip8_OP_8xy4(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;

  u16 sum = chip->registers[Vx] + chip->registers[Vy];

  if (sum > 255U) {
    chip->registers[FLAG_REG] = 1;
  } else {
    chip->registers[FLAG_REG] = 0;
  }

  chip->registers[Vx] = sum & 0xFFu;
}

// Set Vx = Vx - Vy, set VF = NOT borrow.
// If Vx > Vy, then VF is set to 1, otherwise 0. Then Vy is subtracted from Vx,
// and the results stored in Vx.
void Chip8_OP_8xy5(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;

  if (chip->registers[Vx] > chip->registers[Vy]) {
    chip->registers[FLAG_REG] = 1;
  } else {
    chip->registers[FLAG_REG] = 0;
  }

  chip->registers[Vx] -= chip->registers[Vy];
}

// Set Vx = Vx SHR 1.
// If the least-significant bit of Vx is 1, then VF is set to 1, otherwise 0.
// Then Vx is divided by 2.
void Chip8_OP_8xy6(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;

  chip->registers[FLAG_REG] = (chip->registers[Vx] & 0x1u);

  chip->registers[Vx] >>= 1;
}

// Set Vx = Vy - Vx, set VF = NOT borrow.
// If Vy > Vx, then VF is set to 1, otherwise 0. Then Vx is subtracted from Vy,
// and the results stored in Vx.
void Chip8_OP_8xy7(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;

  if (chip->registers[Vy] > chip->registers[Vx]) {
    chip->registers[FLAG_REG] = 1;
  } else {
    chip->registers[FLAG_REG] = 0;
  }

  chip->registers[Vx] = chip->registers[Vy] - chip->registers[Vx];
}

// Set Vx = Vx SHL 1.
// If the most-significant bit of Vx is 1, then VF is set to 1, otherwise to 0.
// Then Vx is multiplied by 2.
void Chip8_OP_8xyE(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;

  chip->registers[FLAG_REG] = (chip->registers[Vx] & 0x80u) >> 7u;

  chip->registers[Vx] <<= 1;
}

// Skip next instruction if Vx != Vy.
void Chip8_OP_9xy0(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;

  if (chip->registers[Vx] != chip->registers[Vy]) {
    chip->pc += 2;
  }
}

// Set I = nnn.
void Chip8_OP_Annn(Chip8 *chip) {
  u16 address = chip->opcode & 0x0FFFu;

  chip->index = address;
}

// Jump to location nnn + V0.
void Chip8_OP_Bnnn(Chip8 *chip) {
  u16 address = chip->opcode & 0x0FFFu;

  chip->pc = chip->registers[0] + address;
}

// Set Vx = random byte AND kk.
void Chip8_OP_Cxkk(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 byte = chip->opcode & 0x00FFu;

  chip->registers[Vx] = randByte() & byte;
}

// Display n-byte sprite starting at memory location I at (Vx, Vy), set VF =
// collision.
void Chip8_OP_Dxyn(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 Vy = (chip->opcode & 0x00F0u) >> 4u;
  u8 height = chip->opcode & 0x000F;

  u8 xPos = chip->registers[Vx] % VIDEO_WIDTH;
  u8 yPos = chip->registers[Vy] % VIDEO_HEIGHT;

  chip->registers[FLAG_REG] = 0;
  for (u8 row = 0; row < height; ++row) {
    u8 spriteByte = chip->memory[chip->index + row];
    for (u8 col = 0; col < 8; ++col) {
      u8 spritePixel = spriteByte & (0x80u >> col);
      u32 *screenPixel =
          &chip->video[(yPos + row) * VIDEO_WIDTH + (xPos + col)];

      if (spritePixel) {
        if (*screenPixel == 0xFFFFFFFF) {
          chip->registers[FLAG_REG] = 1;
        }

        *screenPixel ^= 0xFFFFFFFF;
      }
    }
  }
}

// Skip next instruction if key with the value of Vx is pressed.
void Chip8_OP_Ex9E(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 key = chip->registers[Vx];

  if (chip->keypad[key]) {
    chip->pc += 2;
  }
}

// Skip next instruction if key with the value of Vx is not pressed.
void Chip8_OP_ExA1(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 key = chip->registers[Vx];

  if (!chip->keypad[key]) {
    chip->pc += 2;
  }
}

// Set Vx = delay timer value.
void Chip8_OP_Fx07(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;

  chip->registers[Vx] = chip->delayTimer;
}

// Wait for a key press, store the value of the key in Vx.
void Chip8_OP_Fx0A(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;

  if (chip->keypad[0]) {
    chip->registers[Vx] = 0;
  } else if (chip->keypad[1]) {
    chip->registers[Vx] = 1;
  } else if (chip->keypad[2]) {
    chip->registers[Vx] = 2;
  } else if (chip->keypad[3]) {
    chip->registers[Vx] = 3;
  } else if (chip->keypad[4]) {
    chip->registers[Vx] = 4;
  } else if (chip->keypad[5]) {
    chip->registers[Vx] = 5;
  } else if (chip->keypad[6]) {
    chip->registers[Vx] = 6;
  } else if (chip->keypad[7]) {
    chip->registers[Vx] = 7;
  } else if (chip->keypad[8]) {
    chip->registers[Vx] = 8;
  } else if (chip->keypad[9]) {
    chip->registers[Vx] = 9;
  } else if (chip->keypad[10]) {
    chip->registers[Vx] = 10;
  } else if (chip->keypad[11]) {
    chip->registers[Vx] = 11;
  } else if (chip->keypad[12]) {
    chip->registers[Vx] = 12;
  } else if (chip->keypad[13]) {
    chip->registers[Vx] = 13;
  } else if (chip->keypad[14]) {
    chip->registers[Vx] = 14;
  } else if (chip->keypad[15]) {
    chip->registers[Vx] = 15;
  } else {
    chip->pc -= 2;
  }
}

// Set delay timer = Vx.
void Chip8_OP_Fx15(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;

  chip->delayTimer = chip->registers[Vx];
}

// Set sound timer = Vx.
void Chip8_OP_Fx18(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;

  chip->soundTimer = chip->registers[Vx];
}

// Set I = I + Vx.
void Chip8_OP_Fx1E(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;

  chip->index += chip->registers[Vx];
}

// Set I = location of sprite for digit Vx.
void Chip8_OP_Fx29(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 digit = chip->registers[Vx];

  chip->index = FONTSET_START_ADDRESS + (5 * digit);
}

// Store BCD representation of Vx in memory locations I, I+1, and I+2.
// The interpreter takes the decimal value of Vx, and places the hundreds digit
// in memory at location in I, the tens digit at location I+1, and the ones
// digit at location I+2.
void Chip8_OP_Fx33(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;
  u8 value = chip->registers[Vx];

  chip->memory[chip->index + 2] = value % 10;
  value /= 10;

  chip->memory[chip->index + 1] = value % 10;
  value /= 10;

  chip->memory[chip->index] = value % 10;
}

// Store registers V0 through Vx in memory starting at location I.
void Chip8_OP_Fx55(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;

  for (u8 i = 0; i <= Vx; ++i) {
    chip->memory[chip->index + i] = chip->registers[i];
  }
}

// Read registers V0 through Vx from memory starting at location I.
void Chip8_OP_Fx65(Chip8 *chip) {
  u8 Vx = (chip->opcode & 0x0F00u) >> 8u;

  for (u8 i = 0; i <= Vx; ++i) {
    chip->registers[i] = chip->memory[chip->index + i];
  }
}

void Chip8_Init(Chip8 *chip) {
  memset(chip, 0, sizeof(Chip8));

  chip->pc = START_ADDRESS;

  const u8 fontset[FONTSET_SIZE] = {
      0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
      0x20, 0x60, 0x20, 0x20, 0x70, // 1
      0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
      0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
      0x90, 0x90, 0xF0, 0x10, 0x10, // 4
      0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
      0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
      0xF0, 0x10, 0x20, 0x40, 0x40, // 7
      0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
      0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
      0xF0, 0x90, 0xF0, 0x90, 0x90, // A
      0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
      0xF0, 0x80, 0x80, 0x80, 0xF0, // C
      0xE0, 0x90, 0x90, 0x90, 0xE0, // D
      0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
      0xF0, 0x80, 0xF0, 0x80, 0x80  // F
  };

  for (u8 i = 0; i < FONTSET_SIZE; ++i) {
    chip->memory[FONTSET_START_ADDRESS + i] = fontset[i];
  }

  // Set up function pointer table
  chip->table[0x0] = Chip8_Table0;
  chip->table[0x1] = Chip8_OP_1nnn;
  chip->table[0x2] = Chip8_OP_2nnn;
  chip->table[0x3] = Chip8_OP_3xkk;
  chip->table[0x4] = Chip8_OP_4xkk;
  chip->table[0x5] = Chip8_OP_5xy0;
  chip->table[0x6] = Chip8_OP_6xkk;
  chip->table[0x7] = Chip8_OP_7xkk;
  chip->table[0x8] = Chip8_Table8;
  chip->table[0x9] = Chip8_OP_9xy0;
  chip->table[0xA] = Chip8_OP_Annn;
  chip->table[0xB] = Chip8_OP_Bnnn;
  chip->table[0xC] = Chip8_OP_Cxkk;
  chip->table[0xD] = Chip8_OP_Dxyn;
  chip->table[0xE] = Chip8_TableE;
  chip->table[0xF] = Chip8_TableF;

  for (size_t i = 0; i <= 0xE; i++) {
    chip->table0[i] = Chip8_OP_NULL;
    chip->table8[i] = Chip8_OP_NULL;
    chip->tableE[i] = Chip8_OP_NULL;
  }

  chip->table0[0x0] = Chip8_OP_00E0;
  chip->table0[0xE] = Chip8_OP_00EE;

  chip->table8[0x0] = Chip8_OP_8xy0;
  chip->table8[0x1] = Chip8_OP_8xy1;
  chip->table8[0x2] = Chip8_OP_8xy2;
  chip->table8[0x3] = Chip8_OP_8xy3;
  chip->table8[0x4] = Chip8_OP_8xy4;
  chip->table8[0x5] = Chip8_OP_8xy5;
  chip->table8[0x6] = Chip8_OP_8xy6;
  chip->table8[0x7] = Chip8_OP_8xy7;
  chip->table8[0xE] = Chip8_OP_8xyE;

  chip->tableE[0x1] = Chip8_OP_ExA1;
  chip->tableE[0xE] = Chip8_OP_Ex9E;

  for (size_t i = 0; i <= 0x65; i++) {
    chip->tableF[i] = Chip8_OP_NULL;
  }

  chip->tableF[0x07] = Chip8_OP_Fx07;
  chip->tableF[0x0A] = Chip8_OP_Fx0A;
  chip->tableF[0x15] = Chip8_OP_Fx15;
  chip->tableF[0x18] = Chip8_OP_Fx18;
  chip->tableF[0x1E] = Chip8_OP_Fx1E;
  chip->tableF[0x29] = Chip8_OP_Fx29;
  chip->tableF[0x33] = Chip8_OP_Fx33;
  chip->tableF[0x55] = Chip8_OP_Fx55;
  chip->tableF[0x65] = Chip8_OP_Fx65;
}

void Chip8_Cycle(Chip8 *chip) {
  // Fetch
  chip->opcode = (chip->memory[chip->pc] << 8u) | chip->memory[chip->pc + 1];

  // Increment PC
  chip->pc += 2;

  // Decode and Execute
  chip->table[(chip->opcode & 0xF000u) >> 12u](chip);

  // Decrement the delay timer (if set)
  if (chip->delayTimer > 0) {
    --chip->delayTimer;
  }

  // Decrement the sound timer (if set)
  if (chip->soundTimer > 0) {
    --chip->soundTimer;
  }
}
