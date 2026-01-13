#include "chip8.h"
#include "platform.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
  if (argc != 4) {
    fprintf(stderr, "Usage: %s <Scale> <Delay> <ROM>\n", argv[0]);
    return EXIT_FAILURE;
  }

  int videoScale = atoi(argv[1]);
  int cycleDelay = atoi(argv[2]);
  const char *romFilename = argv[3];
  Platform platform;
  Platform_Init(&platform, "CHIP-8 Emulator", VIDEO_WIDTH * videoScale,
                VIDEO_HEIGHT * videoScale, VIDEO_WIDTH, VIDEO_HEIGHT);

  Chip8 chip8;
  Chip8_Init(&chip8);
  Chip8_LoadRom(&chip8, romFilename);

  int videoPitch = sizeof(chip8.video[0]) * VIDEO_WIDTH;
  bool quit = false;

  while (!quit) {
    quit = Platform_ProcessInput(chip8.keypad);

    Chip8_Cycle(&chip8);

    Platform_Update(&platform, chip8.video, videoPitch);

    SDL_Delay(cycleDelay);
  }

  Platform_Cleanup(&platform);
  return EXIT_SUCCESS;
}
