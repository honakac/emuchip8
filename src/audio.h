#pragma once

#include <SDL2/SDL.h>
#include <math.h>

#define AMPLITUDE 1000
#define SAMPLE_RATE 441000
#define FREQUENCY 300.0

void audio_callback(void* user_data, uint8_t* stream, int len);
