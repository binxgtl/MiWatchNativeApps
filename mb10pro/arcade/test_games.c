#include <assert.h>
#include <stdio.h>
#include "chess.h"
#include "games.h"

static int sq(const char *s) { return s[0] - 'a' + (s[1] - '1') * 8; }
static void play(Chess *game, const char *move)
{
    assert(chess_play(game, sq(move), sq(move + 2), QUEEN));
}

static Chess start;
static Chess tree[4];

static unsigned count_moves(Chess *game, unsigned depth)
{
    static const int promotions[] = {QUEEN, ROOK, BISHOP, KNIGHT};
    if (!depth) return 1;
    unsigned nodes = 0;
    for (int from = 0; from < 64; ++from) {
        for (int to = 0; to < 64; ++to) {
            if (!chess_legal(&game->pos, from, to)) continue;
            unsigned count = chess_promotes(&game->pos, from, to) ? 4 : 1;
            for (unsigned i = 0; i < count; ++i) {
                tree[depth] = *game;
                assert(chess_play(&tree[depth], from, to, promotions[i]));
                nodes += count_moves(&tree[depth], depth - 1);
            }
        }
    }
    return nodes;
}

static void position(const char *board, int side, int ep, unsigned rights)
{
    static const char *upper = " PNBRQK";
    static const char *lower = " pnbrqk";
    chess_reset(&start);
    for (unsigned i = 0; i < 64; ++i) {
        start.pos.board[i] = 0;
        for (int k = PAWN; k <= KING; ++k) {
            if (board[i] == upper[k]) start.pos.board[i] = k;
            if (board[i] == lower[k]) start.pos.board[i] = -k;
        }
    }
    start.pos.side = side;
    start.pos.ep = ep;
    start.pos.rights = rights;
    start.count = 0;
}

static void chess_tests(void)
{
    chess_reset(&start);
    assert(count_moves(&start, 1) == 20);
    assert(count_moves(&start, 2) == 400);
    assert(count_moves(&start, 3) == 8902);
    assert(!chess_legal(&start.pos, sq("e1"), sq("g1")));
    play(&start, "e2e4"); play(&start, "a7a6");
    play(&start, "e4e5"); play(&start, "d7d5"); play(&start, "e5d6");
    assert(start.pos.board[sq("d5")] == EMPTY && start.pos.board[sq("d6")] == PAWN);
    chess_reset(&start);
    play(&start, "f2f3"); play(&start, "e7e5"); play(&start, "g2g4"); play(&start, "d8h4");
    assert(start.result == BLACK_WINS);
    chess_reset(&start);
    play(&start, "g1f3"); play(&start, "g8f6"); play(&start, "b1c3"); play(&start, "b8c6");
    play(&start, "e2e4"); play(&start, "e7e5"); play(&start, "f1e2"); play(&start, "f8e7");
    play(&start, "e1g1"); play(&start, "e8g8");
    assert(start.pos.board[sq("f1")] == ROOK && start.pos.board[sq("f8")] == -ROOK);
    position("....K..." "........" "........" "........" "........" "........"
             "P......." "....k...", WHITE, -1, 0);
    assert(!chess_play(&start, 48, 56, KING));
    assert(chess_play(&start, 48, 56, KNIGHT));
    assert(start.pos.board[56] == KNIGHT && start.result == DEAD_MATERIAL);
    chess_reset(&start);
    for (int i = 0; i < 2; ++i) {
        play(&start, "g1f3"); play(&start, "g8f6");
        play(&start, "f3g1"); play(&start, "f6g8");
    }
    assert(chess_claim(&start) && start.result == DRAW_REPETITION);
    chess_reset(&start); play(&start, "e2e4");
    assert(chess_bot(&start) && start.pos.side == WHITE);
    puts("Chess: perft 20/400/8902, castling, en passant, mate, promotion, draw and bot");
}

static void arcade_tests(void)
{
    BlockGame blocks;
    blocks_reset(&blocks, 3);
    blocks.pieces[0] = 1;
    blocks.pieces[1] = 2;
    for (int y = 0; y < 7; ++y) blocks.row[y] = 128;
    blocks.row[7] = 127;
    assert(!blocks_can_place(&blocks, 0, 0, 7));
    assert(!blocks_can_place(&blocks, 0, -1, 7));
    assert(blocks_can_place(&blocks, 0, 7, 7));
    assert(blocks.row[7] == 127 && blocks.points == 0);
    assert(!blocks_play(&blocks, 1, 7, 7));
    assert(blocks_play(&blocks, 0, 7, 7));
    assert(blocks.points == 25);
    for (int y = 0; y < 8; ++y) assert(blocks.row[y] == 0);
    assert(blocks_has_move(&blocks));
    for (int y = 0; y < 8; ++y) blocks.row[y] = 255;
    assert(!blocks_has_move(&blocks));

    DinoGame dino;
    dino_reset(&dino, 9);
    dino.x = 79;
    assert(dino_tick(&dino));
    dino_jump(&dino);
    while (!dino.score) assert(dino_tick(&dino));
    assert(dino.score == 1);
    while (dino.lift) assert(dino_tick(&dino));
    dino.x = 43;
    assert(!dino_tick(&dino));
    dino_reset(&dino, 9);
    dino_jump(&dino);
    while (dino.speed_y >= 0 || dino.lift + dino.speed_y > 0) assert(dino_tick(&dino));
    dino_jump(&dino);
    unsigned attempts = 0;
    while (dino.speed_y < 0 && attempts++ < 4) assert(dino_tick(&dino));
    assert(dino.speed_y > 0);
    puts("Mosaic: simultaneous row/column clear and game over. Dino: jump, score, collision.");
}

int main(void)
{
    chess_tests();
    arcade_tests();
    return 0;
}
