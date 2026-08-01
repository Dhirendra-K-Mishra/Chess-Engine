#ifndef BOARD_H
#define BOARD_H

#include "types.h"
#include "operation.h"
#include <iostream>

extern const U64 rook_magic_numbers[64];
extern const U64 bishop_magic_numbers[64];

extern U64 rook_attacks[64][4096];
extern U64 bishop_attacks[64][512];
extern U64 rook_masks[64];
extern U64 bishop_masks[64];

void init_magic_tables();
U64 mask_rook_attacks(int square);
U64 mask_bishop_attacks(int square);
U64 rook_attacks_on_the_fly(int square, U64 block);
U64 bishop_attacks_on_the_fly(int square, U64 block);
U64 set_occupancy(int index, int bits_in_mask, U64 mask);

class Board {
public:
    U64 bitboards[12];
    
    U64 occupancies[3];
    
    int side_to_move;
    int en_passant_square;
    int castling_rights;

    Board();
    
    void reset_board();
    void print_board();

    U64 get_white_pawn_single_pushes() const;
    U64 get_white_pawn_double_pushes() const;
    U64 get_white_pawn_attacks() const;
    U64 get_white_pawn_captures() const;
    U64 get_knight_attacks(U64 knights) const;
    U64 get_king_attacks(U64 king) const;

    U64 find_magic_number(int square, int relevant_bits, int bishop) const;

    U64 get_magic_rook_attacks(int square, U64 blockers) const;
    U64 get_magic_bishop_attacks(int square, U64 blockers) const;

    void generate_moves(MoveList *move_list);
    bool make_move_inplace(int move);
    bool in_check(int color) const;
    bool square_attacked(int square, int attacker) const;
    int get_piece_on_square(int square) const;
    std::string to_fen() const;
    bool set_fen(const std::string &fen);
    int material_score() const;
};

#endif