#include "emulator.h"
#include <errno.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>

int main(int argc, char **argv) {
    srand(time(NULL));

    if (argc != 2) {
        fprintf(stderr, "usage: %s FILE\n", argv[0]);
        exit(0);
    }

    FILE *inputFile = fopen(argv[1], "r");
    if (!inputFile) {
        fprintf(stderr, "failed to open file: %s\n", strerror(errno));
        exit(5);
    }

    Emulator *emu = emulator_new();

    emulator_load_program(emu, inputFile);
    fclose(inputFile);

    emulator_loop(emu);

    free(emu);

    return 0;
}
