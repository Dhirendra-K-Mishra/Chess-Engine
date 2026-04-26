#include "board.h"

const U64 rook_magic_numbers[64] = {
    0x8a80104000800020ULL, 0x140002000100040ULL, 0x2801880a0017001ULL, 0x100081001000420ULL,
    0x200020010080420ULL, 0x3001c0002010008ULL, 0x8480008002000100ULL, 0x2080088004402900ULL,
    0x800098204000ULL, 0x2024401000200040ULL, 0x100802000801000ULL, 0x120800800801000ULL,
    0x208808088000400ULL, 0x2802200800400ULL, 0x2200800100020080ULL, 0x801000060821100ULL,
    0x80044006422000ULL, 0x100808020004000ULL, 0x12108a0010204200ULL, 0x140848010000802ULL,
    0x481828014002800ULL, 0x8094004002004100ULL, 0x4010040010010802ULL, 0x200040006043300ULL,
    0x8040810500005000ULL, 0x900410004000220ULL, 0x2000200710034200ULL, 0x520040380020100ULL,
    0x4000020100400100ULL, 0x400402202000812ULL, 0x209009005000802ULL, 0x810800601800400ULL,
    0x4301083214000150ULL, 0x204026458e001401ULL, 0x40204000808000ULL, 0x80086000300220ULL,
    0x200100005011000ULL, 0x40020220081400ULL, 0x20300300200202ULL, 0x4002002002000402ULL,
    0x40000000200000ULL, 0x14000200040000ULL, 0x400808000400020ULL, 0x40080800020000ULL,
    0x400020002008ULL, 0x800200020004ULL, 0x4000000020000ULL, 0x200200020004ULL,
    0x200000002ULL, 0x10040002ULL, 0x20040002ULL, 0x2000000002ULL,
    0x2000000002ULL, 0x100000000000ULL, 0x2000000020000ULL, 0x200000000002ULL,
    0x200000000020ULL, 0x200000000020ULL, 0x100000000020ULL, 0x200000000002ULL,
    0x200000000002ULL, 0x200000000020ULL, 0x200000000020ULL, 0x200000000020ULL
};

// 64 Magic Numbers for Bishops
const U64 bishop_magic_numbers[64] = {
    0x40040844404084ULL, 0x2004208a004208ULL, 0x10190041080202ULL, 0x108060845042010ULL,
    0x581104180800210ULL, 0x2112080446200010ULL, 0x1080820820060210ULL, 0x200410004081114ULL,
    0x4208081520c0811ULL, 0x20202250810816ULL, 0x400241204001142ULL, 0x20000006202010ULL,
    0x100800541008082ULL, 0x242010041020400ULL, 0x41104080101100ULL, 0x802040060080040ULL,
    0x1040340001811ULL, 0x8208004012401ULL, 0x41112448408ULL, 0x1208106900604ULL,
    0x481410100102ULL, 0x21008c8401ULL, 0x40101202084ULL, 0x80208000840401ULL,
    0x201009100021ULL, 0x12040400108ULL, 0x1000422001ULL, 0x2120084400004ULL,
    0x1488102100ULL, 0x101488100100ULL, 0x40208102ULL, 0x8042404014022ULL,
    0x1004112001011ULL, 0x11020002ULL, 0x81110020004ULL, 0x4010202008402ULL,
    0x880400100ULL, 0x408100202ULL, 0x40800010ULL, 0x801080ULL,
    0x8201020208ULL, 0x40004000401020ULL, 0x20002000020ULL, 0x100800ULL,
    0x408002ULL, 0x10000ULL, 0x2ULL, 0x2000ULL,
    0x80040ULL, 0x800ULL, 0x1ULL, 0x800ULL,
    0x1ULL, 0x40ULL, 0x2000ULL, 0x2000ULL,
    0x1ULL, 0x80ULL, 0x1ULL, 0x1ULL,
    0x1ULL, 0x1ULL, 0x8ULL, 0x10ULL
};

U64 rook_attacks[64][4096];
U64 bishop_attacks[64][512];
U64 rook_masks[64];
U64 bishop_masks[64];


Board::Board() {
    reset_board();
    init_magic_tables();
}

void Board::reset_board() {
    // 1. Clear all bitboards and occupancies
    for (int i = 0; i < 12; ++i) bitboards[i] = 0ULL;
    for (int i = 0; i < 3; ++i) occupancies[i] = 0ULL;

    // 2. Set White Pieces using Hexadecimal constants
    bitboards[P] = 0x000000000000FF00ULL; // Rank 2
    bitboards[N] = 0x0000000000000042ULL; // b1, g1 (01000010)
    bitboards[B] = 0x0000000000000024ULL; // c1, f1 (00100100)
    bitboards[R] = 0x0000000000000081ULL; // a1, h1 (10000001)
    bitboards[Q] = 0x0000000000000008ULL; // d1     (00001000)
    bitboards[K] = 0x0000000000000010ULL; // e1     (00010000)

    // 3. Set Black Pieces
    bitboards[p] = 0x00FF000000000000ULL; // Rank 7
    bitboards[n] = 0x4200000000000000ULL; // b8, g8
    bitboards[b] = 0x2400000000000000ULL; // c8, f8
    bitboards[r] = 0x8100000000000000ULL; // a8, h8
    bitboards[q] = 0x0800000000000000ULL; // d8
    bitboards[k] = 0x1000000000000000ULL; // e8

    // 4. Update Occupancies based on the piece bitboards
    for (int i = P; i <= K; i++) occupancies[WHITE] |= bitboards[i];
    for (int i = p; i <= k; i++) occupancies[BLACK] |= bitboards[i];
    occupancies[BOTH] = occupancies[WHITE] | occupancies[BLACK];

    // 5. Set Game State
    side_to_move = WHITE;
    en_passant_square = -1; // -1 or an invalid square enum to indicate none
    
    // Castling rights: using 4 bits to represent (WK, WQ, BK, BQ)
    // 15 is 1111 in binary, meaning all 4 castling rights are available
    castling_rights = 15;   
}

void Board::print_board() {
    std::cout << "\n";
    // String to map our Piece enum to actual characters
    const std::string piece_chars = "PNBRQKpnbrqk";

    // Loop through ranks from top to bottom
    for (int rank = 7; rank >= 0; --rank) {
        std::cout << rank + 1 << "  "; // Print the rank number on the left
        
        // Loop through files from left to right (a to h)
        for (int file = 0; file < 8; ++file) {
            // Calculate the 0-63 square index
            int square = rank * 8 + file;
            int piece = -1;

            // Check all 12 bitboards to see if any piece is on this square
            for (int p = P; p <= k; ++p) {
                if (get_bit(bitboards[p], square)) {
                    piece = p;
                    break;
                }
            }

            // Print the piece character, or a dot if the square is empty
            if (piece != -1) {
                std::cout << piece_chars[piece] << " ";
            } else {
                std::cout << ". ";
            }
        }
        std::cout << "\n";
    }
    // Print the file letters on the bottom
    std::cout << "\n   a b c d e f g h\n\n";
    
    // Print whose turn it is
    std::cout << "Side to move: " << (side_to_move == WHITE ? "White" : "Black") << "\n";
}

U64 Board::get_white_pawn_single_pushes() {
    // 1. Shift all white pawns North by 1 rank (8 squares)
    U64 pushes = bitboards[P] << 8;

    // 2. A pawn can only push if the target square is empty.
    // ~occupancies[BOTH] flips all 1s to 0s, giving us a bitboard of ONLY empty squares.
    // We bitwise AND them together to filter out blocked pawns.
    pushes &= ~occupancies[BOTH];

    return pushes;
}

U64 Board::get_white_pawn_double_pushes() {
    // 1. Take the valid single pushes. This guarantees the square exactly in front is empty.
    U64 single_pushes = get_white_pawn_single_pushes();

    // 2. Shift them North one more time
    U64 double_pushes = single_pushes << 8;

    // 3. Define a mask for Rank 4. 
    // Rank 1 is the rightmost byte, Rank 4 is the 4th byte from the right (FF000000).
    const U64 RANK_4 = 0x00000000FF000000ULL;

    // 4. The destination must be on Rank 4 AND the destination must be empty
    return double_pushes & RANK_4 & ~occupancies[BOTH];
}

U64 Board::get_white_pawn_attacks() {
    const U64 NOT_A_FILE = 0xFEFEFEFEFEFEFEFEULL;
    const U64 NOT_H_FILE = 0x7F7F7F7F7F7F7F7FULL;

    U64 pawns = bitboards[P];

    // North-West attacks (Shift 7). Pawns on the A-file cannot attack West.
    U64 attacks_left = (pawns & NOT_A_FILE) << 7;

    // North-East attacks (Shift 9). Pawns on the H-file cannot attack East.
    U64 attacks_right = (pawns & NOT_H_FILE) << 9;

    // Combine both attack bitboards
    return attacks_left | attacks_right;
}

U64 Board::get_white_pawn_captures() {
    // A capture is simply an attack square that contains an enemy piece
    return get_white_pawn_attacks() & occupancies[BLACK];
}

U64 Board::get_knight_attacks(U64 knights) {
    // File Masks to prevent edge wrapping
    const U64 NOT_A_FILE  = 0xFEFEFEFEFEFEFEFEULL; // Excludes the A file
    const U64 NOT_AB_FILE = 0xFCFCFCFCFCFCFCFCULL; // Excludes the A and B files
    const U64 NOT_H_FILE  = 0x7F7F7F7F7F7F7F7FULL; // Excludes the H file
    const U64 NOT_GH_FILE = 0x3F3F3F3F3F3F3F3FULL; // Excludes the G and H files

    U64 attacks = 0ULL;

    // North shifts (Left shifts)
    attacks |= (knights & NOT_H_FILE) << 17;  // North-North-East
    attacks |= (knights & NOT_A_FILE) << 15;  // North-North-West
    attacks |= (knights & NOT_GH_FILE) << 10; // East-North-East
    attacks |= (knights & NOT_AB_FILE) << 6;  // West-North-West

    // South shifts (Right shifts)
    attacks |= (knights & NOT_H_FILE) >> 15;  // South-South-East
    attacks |= (knights & NOT_A_FILE) >> 17;  // South-South-West
    attacks |= (knights & NOT_GH_FILE) >> 6;  // East-South-East
    attacks |= (knights & NOT_AB_FILE) >> 10; // West-South-West

    return attacks;
}

U64 Board::get_king_attacks(U64 king) {
    const U64 NOT_A_FILE = 0xFEFEFEFEFEFEFEFEULL;
    const U64 NOT_H_FILE = 0x7F7F7F7F7F7F7F7FULL;

    U64 attacks = 0ULL;

    // 1. Horizontal Moves (Shift 1)
    attacks |= (king & NOT_H_FILE) << 1; // East
    attacks |= (king & NOT_A_FILE) >> 1; // West

    // 2. Vertical Moves (Shift 8) - No masks needed
    attacks |= king << 8; // North
    attacks |= king >> 8; // South

    // 3. Diagonal Moves (Shifts 7 and 9)
    attacks |= (king & NOT_H_FILE) << 9; // North-East
    attacks |= (king & NOT_A_FILE) << 7; // North-West
    attacks |= (king & NOT_H_FILE) >> 7; // South-East
    attacks |= (king & NOT_A_FILE) >> 9; // South-West

    return attacks;
}

U64 mask_rook_attacks(int square) {
    U64 attacks = 0ULL;
    
    // Calculate the rank (0-7) and file (0-7) of the given square
    int r = square / 8;
    int f = square % 8;

    // Cast rays in 4 directions, stopping ONE square before the edge
    for (int i = r + 1; i <= 6; i++) attacks |= (1ULL << (i * 8 + f)); // North
    for (int i = r - 1; i >= 1; i--) attacks |= (1ULL << (i * 8 + f)); // South
    for (int i = f + 1; i <= 6; i++) attacks |= (1ULL << (r * 8 + i)); // East
    for (int i = f - 1; i >= 1; i--) attacks |= (1ULL << (r * 8 + i)); // West

    return attacks;
}

U64 mask_bishop_attacks(int square) {
    U64 attacks = 0ULL;
    
    int r = square / 8;
    int f = square % 8;

    // Cast diagonal rays, stopping ONE square before any edge
    for (int i = r + 1, j = f + 1; i <= 6 && j <= 6; i++, j++) attacks |= (1ULL << (i * 8 + j));
    for (int i = r + 1, j = f - 1; i <= 6 && j >= 1; i++, j--) attacks |= (1ULL << (i * 8 + j));
    for (int i = r - 1, j = f + 1; i >= 1 && j <= 6; i--, j++) attacks |= (1ULL << (i * 8 + j));
    for (int i = r - 1, j = f - 1; i >= 1 && j >= 1; i--, j--) attacks |= (1ULL << (i * 8 + j));

    return attacks;
}

U64 set_occupancy(int index, int bits_in_mask, U64 mask) {
    U64 occupancy = 0ULL;

    // Loop through the number of bits in our relevant mask
    for (int i = 0; i < bits_in_mask; i++) {
        // Find the index of the first '1' bit in the mask
        int square = get_lsb_index(mask);

        // Turn that bit off in the mask so we don't count it again
        clear_bit(mask, square);

        // If the i-th bit of our 'index' number is 1, place a blocker on the square
        if (index & (1 << i)) {
            occupancy |= (1ULL << square);
        }
    }

    return occupancy;
}

U64 rook_attacks_on_the_fly(int square, U64 block) {
    U64 attacks = 0ULL;
    int r = square / 8;
    int f = square % 8;

    // North (Vertical Up)
    for (int i = r + 1; i <= 7; i++) { // Must go to 7
        attacks |= (1ULL << (i * 8 + f)); // Must be index (i * 8 + f)
        if ((1ULL << (i * 8 + f)) & block) break;
    }
    // South (Vertical Down)
    for (int i = r - 1; i >= 0; i--) { // Must go to 0
        attacks |= (1ULL << (i * 8 + f));
        if ((1ULL << (i * 8 + f)) & block) break;
    }
    // East (Horizontal Right)
    for (int i = f + 1; i <= 7; i++) {
        attacks |= (1ULL << (r * 8 + i)); // Must be index (r * 8 + i)
        if ((1ULL << (r * 8 + i)) & block) break;
    }
    // West (Horizontal Left)
    for (int i = f - 1; i >= 0; i--) {
        attacks |= (1ULL << (r * 8 + i));
        if ((1ULL << (r * 8 + i)) & block) break;
    }

    return attacks;
}

U64 bishop_attacks_on_the_fly(int square, U64 block) {

    U64 attacks = 0ULL;
    int r = square / 8;
    int f = square % 8;

    // North-East
    for (int i = r + 1, j = f + 1; i <= 7 && j <= 7; i++, j++) {
        attacks |= (1ULL << (i * 8 + j));
        if ((1ULL << (i * 8 + j)) & block) break;
    }
    // North-West
    for (int i = r + 1, j = f - 1; i <= 7 && j >= 0; i++, j--) {
        attacks |= (1ULL << (i * 8 + j));
        if ((1ULL << (i * 8 + j)) & block) break;
    }
    // South-East
    for (int i = r - 1, j = f + 1; i >= 0 && j <= 7; i--, j++) {
        attacks |= (1ULL << (i * 8 + j));
        if ((1ULL << (i * 8 + j)) & block) break;
    }
    // South-West
    for (int i = r - 1, j = f - 1; i >= 0 && j >= 0; i--, j--) {
        attacks |= (1ULL << (i * 8 + j));
        if ((1ULL << (i * 8 + j)) & block) break;
    }

    return attacks;
}

U64 Board::get_magic_rook_attacks(int square, U64 blockers) {
    // 1. Get the pre-calculated mask for this square
    U64 mask = rook_masks[square];
    
    // 2. We only care about the blockers that are INSIDE our mask
    U64 relevant_blockers = blockers & mask;
    
    // 3. The Magic Hash Equation
    int relevant_bits = count_bits(mask);
    int magic_index = (int)((relevant_blockers * rook_magic_numbers[square]) >> (64 - relevant_bits));
    
    // 4. Boom. Instant lookup.
    return rook_attacks[square][magic_index];
}

U64 Board::get_magic_bishop_attacks(int square, U64 blockers) {
    U64 mask = bishop_masks[square];
    U64 relevant_blockers = blockers & mask;
    int relevant_bits = count_bits(mask);
    int magic_index = (int)((relevant_blockers * bishop_magic_numbers[square]) >> (64 - relevant_bits));
    
    return bishop_attacks[square][magic_index];
}

// 64 Magic Numbers for Rooks

void Board::generate_moves(MoveList *move_list) {
    // Reset the move list count
    move_list->count = 0;

    int source_square, target_square;
    U64 bitboard, attacks;

    // ==========================================
    // WHITE KNIGHT MOVES
    // ==========================================
    if (side_to_move == WHITE) {
        // 1. Get the bitboard of all White Knights
        bitboard = bitboards[N];

        // 2. Loop as long as there is at least one Knight left on the bitboard
        while (bitboard) {
            // Find the index of the first Knight (LSB)
            source_square = get_lsb_index(bitboard);

            // Pop (erase) this Knight from our temporary bitboard so we don't process it twice
            clear_bit(bitboard, source_square);

            // 3. Get all attacks for a Knight on this square
            // We pass in a bitboard with ONLY this specific Knight on it
            attacks = get_knight_attacks(1ULL << source_square);

            // 4. A Knight cannot capture its own pieces.
            // ~occupancies[WHITE] gives us a mask of squares that DO NOT have white pieces.
            attacks &= ~occupancies[WHITE];

            // 5. Loop through all valid target squares for this specific Knight
            while (attacks) {
                // Find the index of the attack square
                target_square = get_lsb_index(attacks);
                
                // Pop the attack square
                clear_bit(attacks, target_square);

                // 6. Check if this move is a capture
                // If there is a black piece on the target square, it's a capture
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;

                // 7. Encode the move and add it to the list
                // encode_move(source, target, piece, promoted, capture, double_push, enpassant, castling)
                int move = encode_move(source_square, target_square, N, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }
        
        // ==========================================
        // WHITE KING MOVES (Exact same pattern)
        // ==========================================
        bitboard = bitboards[K];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);
            
            attacks = get_king_attacks(1ULL << source_square);
            attacks &= ~occupancies[WHITE]; // Can't capture own pieces
            
            while (attacks) {
                target_square = get_lsb_index(attacks);
                clear_bit(attacks, target_square);
                
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, K, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }
        // ==========================================
        // WHITE ROOK MOVES
        // ==========================================
        bitboard = bitboards[R];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);
            
            // Magic Lookup! Pass ALL pieces on the board to stop the rays
            attacks = get_magic_rook_attacks(source_square, occupancies[BOTH]);
            
            // Mask out friendly fire
            attacks &= ~occupancies[WHITE]; 
            
            while (attacks) {
                target_square = get_lsb_index(attacks);
                clear_bit(attacks, target_square);
                
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, R, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }
        // ==========================================
        // WHITE BISHOP MOVES
        // ==========================================
        bitboard = bitboards[B];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);
            
            attacks = get_magic_bishop_attacks(source_square, occupancies[BOTH]);
            attacks &= ~occupancies[WHITE]; 
            
            while (attacks) {
                target_square = get_lsb_index(attacks);
                clear_bit(attacks, target_square);
                
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, B, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }

        // ==========================================
        // WHITE QUEEN MOVES
        // ==========================================
        // A Queen is literally just a Rook and a Bishop combined!
        // Correct Queen loop structure
bitboard = bitboards[Q]; 
while (bitboard) {
    source_square = get_lsb_index(bitboard);
    clear_bit(bitboard, source_square); // Erase the queen from the temp board

    attacks = get_magic_rook_attacks(source_square, occupancies[BOTH]) | 
              get_magic_bishop_attacks(source_square, occupancies[BOTH]);
              
    attacks &= ~occupancies[WHITE]; 

    // This inner loop must use the 'attacks' variable!
    while (attacks) {
        target_square = get_lsb_index(attacks);
        clear_bit(attacks, target_square); // Erase the target square bit
        
        int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
        int move = encode_move(source_square, target_square, Q, 0, is_capture, 0, 0, 0);
        add_move(move_list, move);
    }
}
    } else {
        bitboard = bitboards[n]; // Lowercase 'n' for Black Knight

        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);

            attacks = get_knight_attacks(1ULL << source_square);
            
            // A Black Knight cannot capture Black pieces
            attacks &= ~occupancies[BLACK];

            while (attacks) {
                target_square = get_lsb_index(attacks);
                clear_bit(attacks, target_square);

                // If there is a White piece on the target square, it's a capture
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;

                // Pass 'n' as the piece moved
                int move = encode_move(source_square, target_square, n, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }
        
        // ==========================================
        // BLACK KING MOVES
        // ==========================================
        bitboard = bitboards[k]; // Lowercase 'k' for Black King
        
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);
            
            attacks = get_king_attacks(1ULL << source_square);
            
            // A Black King cannot capture Black pieces
            attacks &= ~occupancies[BLACK];
            
            while (attacks) {
                target_square = get_lsb_index(attacks);
                clear_bit(attacks, target_square);
                
                // If there is a White piece on the target square, it's a capture
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;
                
                // Pass 'k' as the piece moved
                int move = encode_move(source_square, target_square, k, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }
        bitboard = bitboards[R];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);
            
            // Magic Lookup! Pass ALL pieces on the board to stop the rays
            attacks = get_magic_rook_attacks(source_square, occupancies[BOTH]);
            
            // Mask out friendly fire
            attacks &= ~occupancies[WHITE]; 
            
            while (attacks) {
                target_square = get_lsb_index(attacks);
                clear_bit(attacks, target_square);
                
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, R, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }

        // ==========================================
        // BLACK ROOK MOVES
        // ==========================================
        bitboard = bitboards[r];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);
            
            attacks = get_magic_rook_attacks(source_square, occupancies[BOTH]);
            attacks &= ~occupancies[BLACK]; 
            
            while (attacks) {
                target_square = get_lsb_index(attacks);
                clear_bit(attacks, target_square);
                
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, r, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }

        // ==========================================
        // BLACK BISHOP MOVES
        // ==========================================
        bitboard = bitboards[b];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);
            
            attacks = get_magic_bishop_attacks(source_square, occupancies[BOTH]);
            attacks &= ~occupancies[BLACK]; 
            
            while (attacks) {
                target_square = get_lsb_index(attacks);
                clear_bit(attacks, target_square);
                
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, b, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }

        // ==========================================
        // BLACK QUEEN MOVES
        // ==========================================
        bitboard = bitboards[q];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);
            
            attacks = get_magic_rook_attacks(source_square, occupancies[BOTH]) | 
                      get_magic_bishop_attacks(source_square, occupancies[BOTH]);
                      
            attacks &= ~occupancies[BLACK]; 
            
            while (attacks) {
                target_square = get_lsb_index(attacks);
                clear_bit(attacks, target_square);
                
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, q, 0, is_capture, 0, 0, 0);
                add_move(move_list, move);
            }
        }
    }
}

void init_magic_tables() {
    for (int square = 0; square < 64; square++) {
        for (int s = 0; s < 64; s++) {
        for (int i = 0; i < 4096; i++) rook_attacks[s][i] = 0ULL;
        for (int i = 0; i < 512; i++) bishop_attacks[s][i] = 0ULL;
        }
        // 1. Save Masks
        rook_masks[square] = mask_rook_attacks(square);
        bishop_masks[square] = mask_bishop_attacks(square);

        // 2. Init Rook Attacks
        int rook_bits = count_bits(rook_masks[square]);
        int rook_indices = (1 << rook_bits);
        for (int index = 0; index < rook_indices; index++) {
            U64 blockers = set_occupancy(index, rook_bits, rook_masks[square]);
            U64 true_attacks = rook_attacks_on_the_fly(square, blockers);
            int magic_index = (int)((blockers * rook_magic_numbers[square]) >> (64 - rook_bits));
            rook_attacks[square][magic_index] = true_attacks;
            if (square == 27 && index == 0) {
    std::cout << "WRITING TO TABLE: d4 index 0. Attack bitboard: " << true_attacks << std::endl;
}
        }
        
        // 3. Init Bishop Attacks
        int bishop_bits = count_bits(bishop_masks[square]);
        int bishop_indices = (1 << bishop_bits); 
        for (int index = 0; index < bishop_indices; index++) {
            U64 blockers = set_occupancy(index, bishop_bits, bishop_masks[square]);
            U64 true_attacks = bishop_attacks_on_the_fly(square, blockers);
            int magic_index = (int)((blockers * bishop_magic_numbers[square]) >> (64 - bishop_bits));
            bishop_attacks[square][magic_index] = true_attacks;
        }
    }
}