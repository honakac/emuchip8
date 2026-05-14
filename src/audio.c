#include "audio.h"

void audio_callback(void* user_data, uint8_t* stream, int len) {
    static double phase = 0;
    int16_t* buffer = (int16_t*)stream;
    int length = len / 2;

    for (int i = 0; i < length; i++) {
        double val = 2.0 * (phase / (2.0 * M_PI)) - 1.0;
        if (val < 0) val = -val;
        val = (val * 2.0) - 1.0;

        buffer[i] = (int16_t)(val * AMPLITUDE);

        phase += (2.0 * M_PI * FREQUENCY) / SAMPLE_RATE;
        if (phase >= 2.0 * M_PI) phase -= 2.0 * M_PI;
    }
}
