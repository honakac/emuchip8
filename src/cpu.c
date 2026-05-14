#include "emulator.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

inline uint16_t stack_pop(Emulator *self) {
    if (self->sp == 0) {
        fputs("cannot stack pop, sp = 0", stderr);
        exit(1);
    }
    return self->stack[--(self->sp)];
}
inline void stack_push(Emulator *self, uint16_t value) {
    if (self->sp >= 16) {
        fputs("cannot stack push, sp >= 16", stderr);
        exit(1);
    }
    self->stack[(self->sp)++] = value;
}

void die_unknown_opcode(uint16_t opcode) {
    fprintf(stderr, "unknown opcode: %04X\n", opcode);
    exit(2);
}

void emulator_cpu_step(Emulator *self) {
    if (self->pc >= MEMORY_SIZE) {
        fputs("program counter >= memory size!", stderr);
        exit(1);
    }
    uint16_t opcode = self->memory[self->pc] << 8 | self->memory[self->pc+1];

    // printf("%04X\n", opcode);

    switch (opcode & 0xF000) {
        case 0x0000:
            switch (opcode & 0x000F) {
                case 0x0000:
                    for (uint16_t i = 0; i < sizeof(self->gfx); i++)
                        self->gfx[i] = 0;
                    self->drawFlag = true;
                    self->pc += 2;
                    break;
                case 0x000E:
                    self->pc = stack_pop(self);
                    self->pc += 2;
                    break;
                default:
                    die_unknown_opcode(opcode);
            }
            break;
        case 0x1000:
            self->pc = (opcode & 0x0FFF);
            break;
        case 0x2000:
            stack_push(self, self->pc);
            self->pc = (opcode & 0x0FFF);
            break;
        case 0x3000:
            if (self->v[(opcode & 0x0F00) >> 8] == (opcode & 0x00FF)) {
    			self->pc += 4;
    		} else {
    			self->pc += 2;
    		}
            break;
        case 0x4000:
            if (self->v[(opcode & 0x0F00) >> 8] != (opcode & 0x00FF)) {
     			self->pc += 4;
      		} else {
     			self->pc += 2;
      		}
            break;
        case 0x5000:
    		if (self->v[(opcode & 0x0F00) >> 8] == self->v[(opcode & 0x00F0) >> 4]) {
       			self->pc += 4;
    		} else {
    			self->pc += 2;
    		}
            break;
        case 0x6000:
            self->v[(opcode & 0x0F00) >> 8] = opcode & 0x00FF;
            self->pc += 2;
            break;
        case 0x7000:
            self->v[(opcode & 0x0F00) >> 8] += opcode & 0x00FF;
            self->pc += 2;
            break;
        case 0x8000:
    		switch (opcode & 0x000F) {
    		    case 0x0000:
                    self->v[(opcode & 0x0F00) >> 8] = self->v[(opcode & 0x00F0) >> 4];
                    self->pc += 2;
                    break;
                case 0x0001:
                    self->v[(opcode & 0x0F00) >> 8] |= self->v[(opcode & 0x00F0) >> 4];
                    self->pc += 2;
                    break;
                case 0x0002:
                    self->v[(opcode & 0x0F00) >> 8] &= self->v[(opcode & 0x00F0) >> 4];
                    self->pc += 2;
                    break;
                case 0x0003:
                    self->v[(opcode & 0x0F00) >> 8] ^= self->v[(opcode & 0x00F0) >> 4];
                    self->pc += 2;
                    break;
          		case 0x0004:
                {
                    uint16_t vx = (opcode & 0x0F00) >> 8;
                    uint16_t vy = (opcode & 0x00F0) >> 4;
                    uint16_t sum = self->v[vx] + self->v[vy];

                    if (sum > 0xFF) {
                        self->v[0xF] = 1;
                    } else {
                        self->v[0xF] = 0;
                    }
                    self->v[vx] = sum & 0xFF;
                    self->pc += 2;
                    break;
                }
                case 0x0005:
                    if (self->v[(opcode & 0x00F0) >> 4] > self->v[(opcode & 0x0F00) >> 8]) {
                        self->v[0xF] = 0;
                    } else {
                        self->v[0xF] = 1;
                    }
                    self->v[(opcode & 0x0F00) >> 8] -= self->v[(opcode & 0x00F0) >> 4];
                    self->pc += 2;
                    break;
                case 0x0006:
                    self->v[0xF] = self->v[(opcode & 0x0F00) >> 8] & 0x1;
                    self->v[(opcode & 0x0F00) >> 8] >>= 1;
                    self->pc += 2;
                    break;
                case 0x0007:
                    if (self->v[(opcode & 0x0F00) >> 8] > self->v[(opcode & 0x00F0) >> 4]) {
                        self->v[0xF] = 0;
                    } else {
                        self->v[0xF] = 1;
                    }
                    self->v[(opcode & 0x0F00) >> 8] = self->v[(opcode & 0x00F0) >> 4] - self->v[(opcode & 0x0F00) >> 8];
                    self->pc += 2;
                    break;
                case 0x000E:
                    self->v[0xF] = self->v[(opcode & 0x0F00) >> 8] >> 7;
                    self->v[(opcode & 0x0F00) >> 8] <<= 1;
                    self->pc += 2;
                    break;
                default:
                    die_unknown_opcode(opcode);
            }
            break;
		case 0x9000:
			if (self->v[(opcode & 0x0F00) >> 8] != self->v[(opcode & 0x00F0) >> 4]) {
				self->pc += 4;
			} else {
				self->pc += 2;
			}
			break;
		case 0xA000:
			self->i = opcode & 0x0FFF;
			self->pc += 2;
			break;
		case 0xB000:
			self->pc = (opcode & 0x0FFF) + self->v[0];
			break;
		case 0xC000:
			self->v[(opcode & 0x0F00) >> 8] = rand() & (opcode & 0x00FF);
			self->pc += 2;
			break;
		case 0xD000:
		{
			uint16_t x = self->v[(opcode & 0x0F00) >> 8];
			uint16_t y = self->v[(opcode & 0x00F0) >> 4];
			uint8_t height = opcode & 0x000F;
			uint16_t pixel;

			self->v[0xF] = 0;
			for (uint16_t yline = 0; yline < height; yline++) {
				pixel = self->memory[self->i + yline];
				for (uint16_t xline = 0; xline < 8; xline++) {
					if ((pixel & (0x80 >> xline)) != 0) {
						uint16_t actualX = (x + xline) % 64;
						uint16_t actualY = (y + yline) % 32;
						uint16_t idx = actualX + (actualY * 64);

						if (self->gfx[idx] == 1) {
							self->v[0xF] = 1;
						}

						self->gfx[idx] ^= 1;
					}
				}
			}

			self->drawFlag = true;
			self->pc += 2;
			break;
		}
		case 0xE000:
			switch (opcode & 0x00FF) {
    			case 0x009E:
    				if (self->keypad[self->v[(opcode & 0x0F00) >> 8]] != 0) {
    					self->pc += 4;
    				} else {
    					self->pc += 2;
    				}
                    break;
    			case 0x00A1:
    				if (self->keypad[self->v[(opcode & 0x0F00) >> 8]] == 0) {
    					self->pc += 4;
    				} else {
    					self->pc += 2;
    				}
                    break;
    			default:
    			    die_unknown_opcode(opcode);
			}
			break;
		case 0xF000:
			switch (opcode & 0x00FF) {
				case 0x0007:
   					self->v[(opcode & 0x0F00) >> 8] = self->delayTimer;
   					self->pc += 2;
                    break;
				case 0x000A:
			    {
   					bool key_pressed = false;

   					for (uint8_t i = 0; i < sizeof(self->keypad); i++) {
  						if (self->keypad[i] != 0) {
 							self->v[(opcode & 0x0F00) >> 8] = i;
 							key_pressed = true;
  						}
   					}

   					if (!key_pressed) {
  						return;
   					}

   					self->pc += 2;
                    break;
				}
				case 0x0015:
   					self->delayTimer = self->v[(opcode & 0x0F00) >> 8];
   					self->pc += 2;
                    break;
				case 0x0018:
   					self->soundTimer = self->v[(opcode & 0x0F00) >> 8];
   					self->pc += 2;
                    break;
				case 0x001E:
   					if (self->i + self->v[(opcode & 0x0F00) >> 8] > 0xFFF) {
  						self->v[0xF] = 1;
   					} else {
  						self->v[0xF] = 0;
   					}
   					self->i += self->v[(opcode&0x0F00)>>8];
   					self->pc += 2;
                    break;
				case 0x0029:
   					self->i = self->v[(opcode&0x0F00)>>8] * 0x5;
   					self->pc += 2;
                    break;
				case 0x0033:
   					self->memory[self->i] =    self->v[(opcode&0x0F00)>>8] / 100;
   					self->memory[self->i+1] = (self->v[(opcode&0x0F00)>>8] / 10) % 10;
   					self->memory[self->i+2] =  self->v[(opcode&0x0F00)>>8]       % 10;
   					self->pc += 2;
                    break;
				case 0x0055:
   					for (uint16_t i = 0; i < ((opcode & 0x0F00) >> 8) + 1; i++) {
  						self->memory[self->i+i] = self->v[i];
   					}
   					//// g.i += ((opcode & 0x0F00) >> 8) + 1
   					self->pc += 2;
                    break;
				case 0x0065:
   					for (uint16_t i = 0; i < ((opcode & 0x0F00) >> 8) + 1; i++) {
  						self->v[i] = self->memory[self->i+i];
   					}
   					//// g.i += ((opcode & 0x0F00) >> 8) + 1
   					self->pc += 2;
                    break;
				default:
				    die_unknown_opcode(opcode);
			}
			break;
		default:
            die_unknown_opcode(opcode);
    }
}

void emulator_cpu_handle(Emulator *self) {
    for (uint8_t i = 0; i < 10; i++) {
        emulator_cpu_step(self);
	}

	if (self->delayTimer > 0) {
		self->delayTimer -= 1;
	}
	if (self->soundTimer > 0) {
		self->soundTimer -= 1;
		SDL_PauseAudioDevice(self->audioDevice, 0);
	} else {
	    SDL_PauseAudioDevice(self->audioDevice, 1);
	}
}
