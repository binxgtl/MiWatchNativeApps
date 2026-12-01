#include "chess.h"

enum { WK = 1, WQ = 2, BK = 4, BQ = 8 };

static int magnitude(int x) { return x < 0 ? -x : x; }
static int sign(int x) { return (x > 0) - (x < 0); }

static void copy_position(Position *out, const Position *in)
{
    for (int i = 0; i < 64; ++i)
        out->board[i] = in->board[i];
    out->side = in->side;
    out->ep = in->ep;
    out->rights = in->rights;
    out->halfmoves = in->halfmoves;
}

static bool line_clear(const Position *p, int from, int to, int dx, int dy)
{
    const int step = sign(dx) + 8 * sign(dy);
    for (int sq = from + step; sq != to; sq += step)
        if (p->board[sq]) return false;
    return true;
}

static bool attacks(const Position *p, int from, int to)
{
    if (from == to) return false;
    int piece = p->board[from];
    int dx = (to & 7) - (from & 7);
    int dy = (to >> 3) - (from >> 3);
    int x = magnitude(dx), y = magnitude(dy);
    switch (magnitude(piece)) {
    case PAWN: return x == 1 && dy == sign(piece);
    case KNIGHT: return (x == 1 && y == 2) || (x == 2 && y == 1);
    case KING: return x <= 1 && y <= 1;
    case BISHOP: return x == y && line_clear(p, from, to, dx, dy);
    case ROOK: return (!x || !y) && line_clear(p, from, to, dx, dy);
    case QUEEN: return (x == y || !x || !y) && line_clear(p, from, to, dx, dy);
    default: return false;
    }
}

static bool attacked(const Position *p, int square, int side)
{
    for (int i = 0; i < 64; ++i)
        if (p->board[i] * side > 0 && attacks(p, i, square)) return true;
    return false;
}

bool chess_checked(const Position *p, int side)
{
    for (int i = 0; i < 64; ++i)
        if (p->board[i] == side * KING) return attacked(p, i, -side);
    return true;
}

static uint8_t rook_right(int sq)
{
    switch (sq) {
    case 0: return WQ;
    case 7: return WK;
    case 56: return BQ;
    case 63: return BK;
    default: return 0;
    }
}

bool chess_promotes(const Position *p, int from, int to)
{
    return magnitude(p->board[from]) == PAWN && (to < 8 || to >= 56);
}

static void make(Position *p, int from, int to, int promotion)
{
    const int piece = p->board[from], side = p->side;
    const int captured = p->board[to];
    p->halfmoves = (captured || magnitude(piece) == PAWN) ? 0 : p->halfmoves + 1;
    p->rights &= ~(rook_right(from) | rook_right(to));
    if (magnitude(piece) == KING) {
        p->rights &= ~(side == WHITE ? (WK | WQ) : (BK | BQ));
        if (magnitude(from - to) == 2) {
            int corner = to > from ? from + 3 : from - 4;
            p->board[(from + to) / 2] = p->board[corner];
            p->board[corner] = EMPTY;
        }
    }
    if (magnitude(piece) == PAWN && to == p->ep && !captured)
        p->board[to - side * 8] = EMPTY;
    p->ep = magnitude(piece) == PAWN && magnitude(to - from) == 16
        ? (from + to) / 2 : -1;
    p->board[to] = chess_promotes(p, from, to) ? side * promotion : piece;
    p->board[from] = EMPTY;
    p->side = -side;
}

static bool can_castle(const Position *p, int from, int to)
{
    int side = p->side;
    if (from != (side == WHITE ? 4 : 60) || magnitude(to - from) != 2)
        return false;
    int direction = sign(to - from);
    int corner = from + (direction > 0 ? 3 : -4);
    if (!(p->rights & rook_right(corner)) || p->board[corner] != side * ROOK ||
        !line_clear(p, from, corner, direction, 0) || attacked(p, from, -side))
        return false;
    Position transit;
    copy_position(&transit, p);
    transit.board[from] = EMPTY;
    transit.board[from + direction] = side * KING;
    return !attacked(&transit, from + direction, -side);
}

bool chess_legal(const Position *p, int from, int to)
{
    if ((unsigned)from >= 64 || (unsigned)to >= 64 || from == to)
        return false;
    int side = p->side, piece = p->board[from] * side;
    int target = p->board[to] * side;
    if (piece <= 0 || target > 0 || target == -KING) return false;
    if (piece == PAWN) {
        if ((from & 7) == (to & 7)) {
            int delta = side * (to - from);
            int home = side == WHITE ? 1 : 6;
            if (target || (delta != 8 && !(delta == 16 && (from >> 3) == home &&
                                            !p->board[from + side * 8])))
                return false;
        } else {
            if (!attacks(p, from, to)) return false;
            if (!target && !(to == p->ep && p->board[to - side * 8] == -side * PAWN))
                return false;
        }
    } else if (!attacks(p, from, to) && !(piece == KING && can_castle(p, from, to))) {
        return false;
    }
    Position next;
    copy_position(&next, p);
    make(&next, from, to, QUEEN);
    return !chess_checked(&next, side);
}

static void key_position(Repetition *key, const Position *p)
{
    for (int i = 0; i < 32; ++i)
        key->board[i] = (p->board[2*i] + KING) | ((p->board[2*i+1] + KING) << 4);
    key->side = p->side;
    key->rights = p->rights;
    key->ep = -1;
    if (p->ep >= 0) {
        int first = p->ep - p->side * 8 - 1;
        for (int sq = first; sq <= first + 2; sq += 2)
            if ((unsigned)sq < 64 && p->board[sq] == p->side * PAWN &&
                chess_legal(p, sq, p->ep)) key->ep = p->ep;
    }
}

static bool keys_equal(const Repetition *a, const Repetition *b)
{
    if (a->side != b->side || a->rights != b->rights || a->ep != b->ep) return false;
    for (int i = 0; i < 32; ++i)
        if (a->board[i] != b->board[i]) return false;
    return true;
}

static unsigned occurrences(const Chess *g, const Repetition *key)
{
    unsigned found = 0;
    for (unsigned i = 0; i < g->count; ++i)
        found += keys_equal(&g->history[i], key);
    return found;
}

static bool no_moves(const Position *p)
{
    for (int from = 0; from < 64; ++from) {
        if (p->board[from] * p->side <= 0) continue;
        for (int to = 0; to < 64; ++to)
            if (chess_legal(p, from, to)) return false;
    }
    return true;
}

static bool dead_material(const Position *p)
{
    int bishops = 0, knights = 0, bishop_color = -1;
    for (int sq = 0; sq < 64; ++sq) {
        int piece = magnitude(p->board[sq]);
        if (piece == EMPTY || piece == KING) continue;
        if (piece == KNIGHT) {
            ++knights;
        } else if (piece == BISHOP) {
            int color = ((sq & 7) + (sq >> 3)) & 1;
            if (bishop_color >= 0 && bishop_color != color) return false;
            bishop_color = color;
            ++bishops;
        } else {
            return false;
        }
    }
    return !knights || bishops + knights == 1;
}

void chess_reset(Chess *g)
{
    static const int8_t back[8] = {ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK};
    for (int i = 0; i < 64; ++i) g->pos.board[i] = EMPTY;
    for (int file = 0; file < 8; ++file) {
        g->pos.board[file] = back[file];
        g->pos.board[8 + file] = PAWN;
        g->pos.board[48 + file] = -PAWN;
        g->pos.board[56 + file] = -back[file];
    }
    g->pos.side = WHITE;
    g->pos.ep = -1;
    g->pos.rights = WK | WQ | BK | BQ;
    g->pos.halfmoves = 0;
    g->result = PLAYING;
    g->count = 1;
    key_position(&g->history[0], &g->pos);
}

static bool valid_promotion(const Position *p, int from, int to, int promotion)
{
    return !chess_promotes(p, from, to) ||
        (promotion >= KNIGHT && promotion <= QUEEN);
}

bool chess_play(Chess *g, int from, int to, int promotion)
{
    if (g->result != PLAYING || !chess_legal(&g->pos, from, to) ||
        !valid_promotion(&g->pos, from, to, promotion)) return false;
    make(&g->pos, from, to, promotion);
    if (!g->pos.halfmoves) g->count = 0;
    key_position(&g->history[g->count], &g->pos);
    ++g->count;
    if (no_moves(&g->pos))
        g->result = !chess_checked(&g->pos, g->pos.side) ? STALEMATE :
            g->pos.side == WHITE ? BLACK_WINS : WHITE_WINS;
    else if (dead_material(&g->pos)) g->result = DEAD_MATERIAL;
    else if (g->pos.halfmoves >= 150) g->result = DRAW_MOVE_LIMIT;
    else if (occurrences(g, &g->history[g->count - 1]) >= 5) g->result = DRAW_REPETITION;
    return true;
}

bool chess_claim(Chess *g)
{
    if (g->result != PLAYING) return false;
    if (g->pos.halfmoves >= 100) g->result = DRAW_MOVE_LIMIT;
    else if (occurrences(g, &g->history[g->count - 1]) >= 3) g->result = DRAW_REPETITION;
    return g->result != PLAYING;
}

bool chess_claim_move(Chess *g, int from, int to, int promotion)
{
    if (g->result != PLAYING || !chess_legal(&g->pos, from, to) ||
        !valid_promotion(&g->pos, from, to, promotion)) return false;
    Position next;
    copy_position(&next, &g->pos);
    make(&next, from, to, promotion);
    if (!next.halfmoves) return false;
    Repetition key;
    key_position(&key, &next);
    if (next.halfmoves >= 100) g->result = DRAW_MOVE_LIMIT;
    else if (occurrences(g, &key) >= 2) g->result = DRAW_REPETITION;
    return g->result != PLAYING;
}

bool chess_bot(Chess *g)
{
    static const int material[] = {0, 100, 310, 330, 500, 900, 0};
    const Position *p = &g->pos;
    int best_from = -1, best_to = -1, best_score = -30000;
    if (g->result != PLAYING) return false;
    for (int from = 0; from < 64; ++from) {
        if (p->board[from] * p->side <= 0) continue;
        for (int to = 0; to < 64; ++to) {
            if (!chess_legal(p, from, to)) continue;
            Position next;
            copy_position(&next, p);
            make(&next, from, to, QUEEN);
            int capture = material[magnitude(p->board[to])];
            if (magnitude(p->board[from]) == PAWN && to == p->ep) capture = material[PAWN];
            int advance = 14 - magnitude(2 * (to & 7) - 7) - magnitude(2 * (to >> 3) - 7);
            int score = capture + 2 * advance;
            if (chess_promotes(p, from, to)) score += 800;
            if (attacked(&next, to, next.side)) score -= material[magnitude(next.board[to])];
            if (chess_checked(&next, next.side)) score += 20;
            if (score > best_score) {
                best_score = score;
                best_from = from;
                best_to = to;
            }
        }
    }
    return chess_play(g, best_from, best_to, QUEEN);
}
