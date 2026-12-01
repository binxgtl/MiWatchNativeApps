#ifndef MB10P_ARCADE_GAMES_H
#define MB10P_ARCADE_GAMES_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t row[8];
    uint8_t pieces[3];
    unsigned points;
    uint32_t seed;
} BlockGame;

uint32_t arcade_random(uint32_t *seed);
void blocks_reset(BlockGame *game, uint32_t seed);
bool blocks_play(BlockGame *game, int slot, int x, int y);
bool blocks_can_place(const BlockGame *game, int slot, int x, int y);
bool blocks_has_move(const BlockGame *game);
uint16_t blocks_shape(int index);

typedef struct {
    int x;
    int height;
    int lift;
    int speed_y;
    unsigned jump_buffer;
    unsigned ticks;
    unsigned score;
    uint32_t seed;
} DinoGame;

enum { DINO_X = 34, DINO_WIDTH = 31, DINO_PERIOD_MS = 33 };

void dino_reset(DinoGame *game, uint32_t seed);
void dino_jump(DinoGame *game);
bool dino_tick(DinoGame *game);

#endif
