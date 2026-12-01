#include "games.h"

uint32_t arcade_random(uint32_t *seed)
{
    *seed = *seed * 1664525u + 1013904223u;
    return *seed >> 16;
}

static const uint16_t shapes[] = {
    0x0001, 0x0003, 0x0011, 0x0007, 0x0111, 0x0033, 0x0013,
    0x0031, 0x0023, 0x0032, 0x0017, 0x0071, 0x0072, 0x0223,
    0x0777, 0x000f, 0x1111, 0x0063, 0x0036,
};

static void deal(BlockGame *g)
{
    for (unsigned i = 0; i < 3; ++i)
        g->pieces[i] = 1 + arcade_random(&g->seed) % (sizeof(shapes) / sizeof(shapes[0]));
}

uint16_t blocks_shape(int index)
{
    return index ? shapes[index - 1] : 0;
}

void blocks_reset(BlockGame *g, uint32_t seed)
{
    for (int y = 0; y < 8; ++y) g->row[y] = 0;
    g->points = 0;
    g->seed = seed;
    deal(g);
}

static bool fits(const BlockGame *g, uint16_t shape, int x, int y)
{
    if (!shape || (unsigned)x >= 8 || (unsigned)y >= 8) return false;
    for (int offset = 0; shape; ++offset, shape >>= 4) {
        unsigned bits = (shape & 15u) << x;
        if (y + offset >= 8 || bits > 255 || (g->row[y + offset] & bits))
            return false;
    }
    return true;
}

bool blocks_play(BlockGame *g, int slot, int x, int y)
{
    if ((unsigned)slot >= 3) return false;
    uint16_t shape = blocks_shape(g->pieces[slot]);
    if (!fits(g, shape, x, y)) return false;
    for (int dy = 0; shape; ++dy, shape >>= 4) {
        unsigned bits = shape & 15u;
        g->row[y + dy] |= bits << x;
        while (bits) {
            ++g->points;
            bits &= bits - 1;
        }
    }

    unsigned full_rows = 0, full_cols = 255;
    for (int dy = 0; dy < 8; ++dy) {
        if (g->row[dy] == 255) full_rows |= 1u << dy;
        full_cols &= g->row[dy];
    }
    for (int n = 0; n < 8; ++n) {
        if (full_rows & (1u << n)) {
            g->row[n] = 0;
            g->points += 12;
        }
        if (full_cols & (1u << n)) g->points += 12;
        g->row[n] &= ~full_cols;
    }
    g->pieces[slot] = 0;
    if (!(g->pieces[0] | g->pieces[1] | g->pieces[2])) deal(g);
    return true;
}

bool blocks_has_move(const BlockGame *g)
{
    for (int i = 0; i < 3; ++i) {
        uint16_t shape = blocks_shape(g->pieces[i]);
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x)
                if (fits(g, shape, x, y)) return true;
    }
    return false;
}

void dino_reset(DinoGame *g, uint32_t seed)
{
    g->x = 300;
    g->height = 28;
    g->lift = 0;
    g->speed_y = 0;
    g->ticks = 0;
    g->score = 0;
    g->seed = seed;
}

void dino_jump(DinoGame *g)
{
    if (!g->lift && !g->speed_y) g->speed_y = 17;
}

bool dino_tick(DinoGame *g)
{
    if (g->lift || g->speed_y) {
        g->lift += g->speed_y;
        g->speed_y -= 2;
        if (g->lift <= 0) {
            g->lift = 0;
            g->speed_y = 0;
        }
    }
    ++g->ticks;
    g->x -= 5 + (g->score < 6 ? g->score : 6);
    if (g->x < 42 && g->x + 16 > 18 && g->lift < g->height)
        return false;
    if (g->x + 16 < 0) {
        ++g->score;
        g->x = 300 + (int)(arcade_random(&g->seed) % 34);
        g->height = 20 + (int)(arcade_random(&g->seed) % 17);
    }
    return true;
}
