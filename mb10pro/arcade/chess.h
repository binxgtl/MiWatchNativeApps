#ifndef MB10P_ARCADE_CHESS_H
#define MB10P_ARCADE_CHESS_H

#include <stdbool.h>
#include <stdint.h>

enum { EMPTY, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING };
enum { WHITE = 1, BLACK = -1 };
enum ChessResult { PLAYING, WHITE_WINS, BLACK_WINS, STALEMATE, DEAD_MATERIAL,
                   DRAW_REPETITION, DRAW_MOVE_LIMIT };

typedef struct {
    int8_t board[64];
    int8_t side;
    int8_t ep;
    uint8_t rights;
    uint8_t halfmoves;
} Position;

typedef struct {
    uint8_t board[32];
    int8_t side;
    int8_t ep;
    uint8_t rights;
} Repetition;

typedef struct {
    Position pos;
    Repetition history[151];
    unsigned count;
    enum ChessResult result;
} Chess;

bool chess_checked(const Position *pos, int side);
bool chess_legal(const Position *pos, int from, int to);
bool chess_promotes(const Position *pos, int from, int to);
void chess_reset(Chess *game);
bool chess_play(Chess *game, int from, int to, int promotion);
bool chess_claim(Chess *game);
bool chess_claim_move(Chess *game, int from, int to, int promotion);
bool chess_bot(Chess *game);

#endif
