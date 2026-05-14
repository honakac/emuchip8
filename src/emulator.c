#include "emulator.h"
#include "cpu.h"
#include "fontset.h"
#include "audio.h"
#include <SDL2/SDL_error.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

Emulator *emulator_new(void) {
    if (SDL_Init(SDL_INIT_AUDIO) < 0) {
        fprintf(stderr, "failed to init video and audio: %s\n", SDL_GetError());
        exit(1);
    }

    Emulator *emu = malloc(sizeof(Emulator));
    if (!emu) {
        fprintf(stderr, "failed allocate %zu\n", sizeof(Emulator));
        exit(1);
    }

    emu->pc = PROGRAM_START;

    for (uint8_t i = 0; i < FONTSET_SIZE; i++) {
        emu->memory[i] = fontset[i];
    }

    emu->window = SDL_CreateWindow("CHIP-8 Emulator",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 320, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    emu->renderer = SDL_CreateRenderer(emu->window, -1, SDL_RENDERER_ACCELERATED);

    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 2048;
    want.callback = audio_callback;

    emu->audioDevice = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);

    SDL_PauseAudioDevice(emu->audioDevice, 1);

    return emu;
}

void handleInput(uint8_t* keypad) {
    const uint8_t* state = SDL_GetKeyboardState(NULL);

    for (int i = 0; i < 16; ++i) {
        keypad[i] = 0;
    }

    if (state[SDL_SCANCODE_1]) keypad[0x1] = 1;
    if (state[SDL_SCANCODE_2]) keypad[0x2] = 1;
    if (state[SDL_SCANCODE_3]) keypad[0x3] = 1;
    if (state[SDL_SCANCODE_4]) keypad[0xC] = 1;

    if (state[SDL_SCANCODE_Q]) keypad[0x4] = 1;
    if (state[SDL_SCANCODE_W]) keypad[0x5] = 1;
    if (state[SDL_SCANCODE_E]) keypad[0x6] = 1;
    if (state[SDL_SCANCODE_R]) keypad[0xD] = 1;

    if (state[SDL_SCANCODE_A]) keypad[0x7] = 1;
    if (state[SDL_SCANCODE_S]) keypad[0x8] = 1;
    if (state[SDL_SCANCODE_D]) keypad[0x9] = 1;
    if (state[SDL_SCANCODE_F]) keypad[0xE] = 1;

    if (state[SDL_SCANCODE_Z]) keypad[0xA] = 1;
    if (state[SDL_SCANCODE_X]) keypad[0x0] = 1;
    if (state[SDL_SCANCODE_C]) keypad[0xB] = 1;
    if (state[SDL_SCANCODE_V]) keypad[0xF] = 1;
}

void emulator_loop(Emulator *self) {
    bool quit = false;
    SDL_Event e;

    SDL_Texture *texture = SDL_CreateTexture(
        self->renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        SCREEN_WIDTH, SCREEN_HEIGHT
    );

    uint32_t displayBuffer[sizeof(self->gfx)];

    while (!quit) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) quit = true;
        }

        handleInput(self->keypad);

        emulator_cpu_handle(self);

        for (uint16_t i = 0; i < sizeof(self->gfx); i++) {
            displayBuffer[i] = (self->gfx[i] >= 1) ? 0xFFFFFFFF : 0x000000FF;
        }

        // SDL_RenderClear(self->renderer);

        // if (self->drawFlag) {
        //     self->drawFlag = false;
            SDL_UpdateTexture(texture, NULL, displayBuffer, SCREEN_WIDTH * sizeof(uint32_t));
            SDL_RenderCopy(self->renderer, texture, NULL, NULL);
        // }

        SDL_RenderPresent(self->renderer);

        SDL_Delay(1000/60);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(self->renderer);
    SDL_DestroyWindow(self->window);
    SDL_Quit();
}

void emulator_load_program(Emulator *self, FILE *file) {
    size_t size = fread(self->memory + PROGRAM_START, PROGRAM_SIZE, sizeof(uint8_t), file);
    if (size >= PROGRAM_SIZE) {
        fprintf(stderr, "program size is too large for memory, size=%zu\n", size);
        exit(3);
    }
}
