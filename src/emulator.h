#pragma once

#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdbool.h>

#define SCREEN_WIDTH 64
#define SCREEN_HEIGHT 32

#define MEMORY_SIZE 4096

#define PROGRAM_START 0x200
#define PROGRAM_SIZE MEMORY_SIZE - PROGRAM_START

typedef struct Emulator {
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_AudioDeviceID audioDevice;

    uint8_t memory[MEMORY_SIZE];
    uint8_t gfx[SCREEN_WIDTH*SCREEN_HEIGHT];
    uint8_t v[16];
    uint8_t keypad[16];
    uint16_t stack[16];

    uint16_t pc;
    uint16_t sp;
    uint16_t i;

    uint8_t delayTimer;
    uint8_t soundTimer;

    bool drawFlag;
} Emulator;

Emulator *emulator_new(void);
void emulator_loop(Emulator *self);
void emulator_load_program(Emulator *self, FILE *file);
