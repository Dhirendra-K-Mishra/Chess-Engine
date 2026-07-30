#ifndef TYPES_H
#define TYPES_H

#include <cstdint>

typedef uint64_t U64;

enum Color {
    WHITE, 
    BLACK, 
    BOTH
};

enum Piece {
    P, N, B, R, Q, K,
    p, n, b, r, q, k
};

enum Square {
    a1, b1, c1, d1, e1, f1, g1, h1,
    a2, b2, c2, d2, e2, f2, g2, h2,
    a3, b3, c3, d3, e3, f3, g3, h3,
    a4, b4, c4, d4, e4, f4, g4, h4,
    a5, b5, c5, d5, e5, f5, g5, h5,
    a6, b6, c6, d6, e6, f6, g6, h6,
    a7, b7, c7, d7, e7, f7, g7, h7,
    a8, b8, c8, d8, e8, f8, g8, h8
};

#define encode_move(source, target, piece, promoted, capture, double_push, enpassant, castling) \
    (source) |          \
    (target << 6) |     \
    (piece << 12) |     \
    (promoted << 16) |  \
    (capture << 20) |   \
    (double_push << 21) | \
    (enpassant << 22) | \
    (castling << 23)

#define get_move_source(move)    (move & 0x3f)
#define get_move_target(move)    ((move >> 6) & 0x3f)
#define get_move_piece(move)     ((move >> 12) & 0xf)
#define get_move_promoted(move)  ((move >> 16) & 0xf)
#define get_move_capture(move)   ((move >> 20) & 0x1)
#define get_move_double(move)    ((move >> 21) & 0x1)
#define get_move_enpassant(move) ((move >> 22) & 0x1)
#define get_move_castling(move)  ((move >> 23) & 0x1)

struct MoveList {
    static constexpr int MAX_MOVES = 256;
    int moves[MAX_MOVES]{};
    int count = 0;
};

inline void add_move(MoveList *move_list, int move) {
    if (move_list != nullptr && move_list->count >= 0 &&
        move_list->count < MoveList::MAX_MOVES) {
        move_list->moves[move_list->count] = move;
        move_list->count++;
    }
}

#endif
