#include "board.h"

#include <mutex>
#include <string>
#include <sstream>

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

U64 Board::get_white_pawn_single_pushes() const {
    // 1. Shift all white pawns North by 1 rank (8 squares)
    U64 pushes = bitboards[P] << 8;

    // 2. A pawn can only push if the target square is empty.
    // ~occupancies[BOTH] flips all 1s to 0s, giving us a bitboard of ONLY empty squares.
    // We bitwise AND them together to filter out blocked pawns.
    pushes &= ~occupancies[BOTH];

    return pushes;
}

U64 Board::get_white_pawn_double_pushes() const {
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

U64 Board::get_white_pawn_attacks() const {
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

U64 Board::get_white_pawn_captures() const {
    // A capture is simply an attack square that contains an enemy piece
    return get_white_pawn_attacks() & occupancies[BLACK];
}

U64 Board::get_knight_attacks(U64 knights) const {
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

U64 Board::get_king_attacks(U64 king) const {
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
    if (!is_valid_square(square)) {
        return 0ULL;
    }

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
    if (!is_valid_square(square)) {
        return 0ULL;
    }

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

    if (bits_in_mask < 0 || bits_in_mask > 64) {
        return occupancy;
    }

    // Loop through the number of bits in our relevant mask
    for (int i = 0; i < bits_in_mask; i++) {
        // Find the index of the first '1' bit in the mask
        const int square = get_lsb_index(mask);
        if (square < 0) {
            return occupancy;
        }

        // Turn that bit off in the mask so we don't count it again
        clear_bit(mask, square);

        // If the i-th bit of our 'index' number is 1, place a blocker on the square
        if ((static_cast<U64>(static_cast<unsigned int>(index)) & (1ULL << i)) != 0ULL) {
            occupancy |= (1ULL << square);
        }
    }

    return occupancy;
}

U64 rook_attacks_on_the_fly(int square, U64 block) {
    if (!is_valid_square(square)) {
        return 0ULL;
    }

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
    if (!is_valid_square(square)) {
        return 0ULL;
    }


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

U64 Board::get_magic_rook_attacks(int square, U64 blockers) const {
    if (!is_valid_square(square)) {
        return 0ULL;
    }

    // 1. Get the pre-calculated mask for this square
    U64 mask = rook_masks[square];
    
    // 2. We only care about the blockers that are INSIDE our mask
    U64 relevant_blockers = blockers & mask;
    
    // 3. The Magic Hash Equation
    int relevant_bits = count_bits(mask);
    const int magic_index = static_cast<int>((relevant_blockers * rook_magic_numbers[square]) >> (64 - relevant_bits));
    
    return magic_index >= 0 && magic_index < 4096 ? rook_attacks[square][magic_index] : 0ULL;
}

U64 Board::get_magic_bishop_attacks(int square, U64 blockers) const {
    if (!is_valid_square(square)) {
        return 0ULL;
    }

    U64 mask = bishop_masks[square];
    U64 relevant_blockers = blockers & mask;
    int relevant_bits = count_bits(mask);
    const int magic_index = static_cast<int>((relevant_blockers * bishop_magic_numbers[square]) >> (64 - relevant_bits));
    
    return magic_index >= 0 && magic_index < 512 ? bishop_attacks[square][magic_index] : 0ULL;
}

// 64 Magic Numbers for Rooks

void Board::generate_moves(MoveList *move_list) {
    if (move_list == nullptr) return;
    move_list->count = 0;

    int source_square, target_square;
    U64 bitboard, attacks;

    const int side = side_to_move;

    // Helper lambda to test move legality by simulating on a copy
    auto is_legal = [&](int move) {
        Board tmp = *this;
        tmp.make_move_inplace(move);
        return !tmp.in_check(side);
    };

    // ------ PAWN MOVES ------
    if (side == WHITE) {
        bitboard = bitboards[P];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);

            int srcRank = source_square / 8;
            int oneStep = source_square + 8;
            if (oneStep < 64 && !get_bit(occupancies[BOTH], oneStep)) {
                // Promotion if reaching rank 8
                if (oneStep >= 56) {
                    int move = encode_move(source_square, oneStep, P, Q, 0, 0, 0, 0);
                    if (is_legal(move)) add_move(move_list, move);
                } else {
                    int move = encode_move(source_square, oneStep, P, 0, 0, 0, 0, 0);
                    if (is_legal(move)) add_move(move_list, move);
                    // double push
                    if (srcRank == 1) {
                        int twoStep = source_square + 16;
                        if (!get_bit(occupancies[BOTH], twoStep)) {
                            int mv = encode_move(source_square, twoStep, P, 0, 0, 1, 0, 0);
                            if (is_legal(mv)) add_move(move_list, mv);
                        }
                    }
                }
            }
            // Captures
            for (int d : {7,9}) {
                int tgt = source_square + d;
                if (tgt >=0 && tgt < 64) {
                    // exclude wrap-around files
                    int sf = source_square % 8, tf = tgt % 8;
                    if (abs(sf - tf) == 1) {
                        if (get_bit(occupancies[BLACK], tgt)) {
                            if (tgt >= 56) {
                                int move = encode_move(source_square, tgt, P, Q, 1, 0, 0, 0);
                                if (is_legal(move)) add_move(move_list, move);
                            } else {
                                int move = encode_move(source_square, tgt, P, 0, 1, 0, 0, 0);
                                if (is_legal(move)) add_move(move_list, move);
                            }
                        }
                        // en-passant
                        if (en_passant_square == tgt) {
                            int mv = encode_move(source_square, tgt, P, 0, 1, 0, 1, 0);
                            if (is_legal(mv)) add_move(move_list, mv);
                        }
                    }
                }
            }
        }
    } else {
        // Black pawns
        bitboard = bitboards[p];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);

            int srcRank = source_square / 8;
            int oneStep = source_square - 8;
            if (oneStep >= 0 && !get_bit(occupancies[BOTH], oneStep)) {
                if (oneStep < 8) {
                    int move = encode_move(source_square, oneStep, p, q, 0, 0, 0, 0);
                    if (is_legal(move)) add_move(move_list, move);
                } else {
                    int move = encode_move(source_square, oneStep, p, 0, 0, 0, 0, 0);
                    if (is_legal(move)) add_move(move_list, move);
                    if (srcRank == 6) {
                        int twoStep = source_square - 16;
                        if (!get_bit(occupancies[BOTH], twoStep)) {
                            int mv = encode_move(source_square, twoStep, p, 0, 0, 1, 0, 0);
                            if (is_legal(mv)) add_move(move_list, mv);
                        }
                    }
                }
            }
            for (int d : {-7,-9}) {
                int tgt = source_square + d;
                if (tgt >=0 && tgt < 64) {
                    int sf = source_square % 8, tf = tgt % 8;
                    if (abs(sf - tf) == 1) {
                        if (get_bit(occupancies[WHITE], tgt)) {
                            if (tgt < 8) {
                                int move = encode_move(source_square, tgt, p, q, 1, 0, 0, 0);
                                if (is_legal(move)) add_move(move_list, move);
                            } else {
                                int move = encode_move(source_square, tgt, p, 0, 1, 0, 0, 0);
                                if (is_legal(move)) add_move(move_list, move);
                            }
                        }
                        if (en_passant_square == tgt) {
                            int mv = encode_move(source_square, tgt, p, 0, 1, 0, 1, 0);
                            if (is_legal(mv)) add_move(move_list, mv);
                        }
                    }
                }
            }
        }
    }

    // ------ OTHER PIECES (reuse previous code pattern, but filter by legality) ------
    // Knights
    if (side == WHITE) {
        bitboard = bitboards[N];
        while (bitboard) {
            source_square = get_lsb_index(bitboard);
            clear_bit(bitboard, source_square);
            attacks = get_knight_attacks(1ULL << source_square) & ~occupancies[WHITE];
            while (attacks) {
                target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, N, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
        // King
        bitboard = bitboards[K];
        while (bitboard) {
            source_square = get_lsb_index(bitboard); clear_bit(bitboard, source_square);
            attacks = get_king_attacks(1ULL << source_square) & ~occupancies[WHITE];
            while (attacks) { target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, K, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
        // Rooks
        bitboard = bitboards[R];
        while (bitboard) { source_square = get_lsb_index(bitboard); clear_bit(bitboard, source_square);
            attacks = get_magic_rook_attacks(source_square, occupancies[BOTH]) & ~occupancies[WHITE];
            while (attacks) { target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, R, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
        // Bishops
        bitboard = bitboards[B];
        while (bitboard) { source_square = get_lsb_index(bitboard); clear_bit(bitboard, source_square);
            attacks = get_magic_bishop_attacks(source_square, occupancies[BOTH]) & ~occupancies[WHITE];
            while (attacks) { target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, B, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
        // Queen
        bitboard = bitboards[Q];
        while (bitboard) { source_square = get_lsb_index(bitboard); clear_bit(bitboard, source_square);
            attacks = (get_magic_rook_attacks(source_square, occupancies[BOTH]) | get_magic_bishop_attacks(source_square, occupancies[BOTH])) & ~occupancies[WHITE];
            while (attacks) { target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[BLACK], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, Q, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
    } else {
        // Black other pieces
        bitboard = bitboards[n];
        while (bitboard) { source_square = get_lsb_index(bitboard); clear_bit(bitboard, source_square);
            attacks = get_knight_attacks(1ULL << source_square) & ~occupancies[BLACK];
            while (attacks) { target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, n, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
        bitboard = bitboards[k];
        while (bitboard) { source_square = get_lsb_index(bitboard); clear_bit(bitboard, source_square);
            attacks = get_king_attacks(1ULL << source_square) & ~occupancies[BLACK];
            while (attacks) { target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, k, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
        bitboard = bitboards[r];
        while (bitboard) { source_square = get_lsb_index(bitboard); clear_bit(bitboard, source_square);
            attacks = get_magic_rook_attacks(source_square, occupancies[BOTH]) & ~occupancies[BLACK];
            while (attacks) { target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, r, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
        bitboard = bitboards[b];
        while (bitboard) { source_square = get_lsb_index(bitboard); clear_bit(bitboard, source_square);
            attacks = get_magic_bishop_attacks(source_square, occupancies[BOTH]) & ~occupancies[BLACK];
            while (attacks) { target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, b, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
        bitboard = bitboards[q];
        while (bitboard) { source_square = get_lsb_index(bitboard); clear_bit(bitboard, source_square);
            attacks = (get_magic_rook_attacks(source_square, occupancies[BOTH]) | get_magic_bishop_attacks(source_square, occupancies[BOTH])) & ~occupancies[BLACK];
            while (attacks) { target_square = get_lsb_index(attacks); clear_bit(attacks, target_square);
                int is_capture = get_bit(occupancies[WHITE], target_square) ? 1 : 0;
                int move = encode_move(source_square, target_square, q, 0, is_capture, 0, 0, 0);
                if (is_legal(move)) add_move(move_list, move);
            }
        }
    }

    // Castling (basic): check castling rights and empty squares and that king doesn't pass through check
    if (side == WHITE) {
        int king_sq = get_lsb_index(bitboards[K]);
        if ((castling_rights & 1) && king_sq == 4) { // WK
            // squares f1 (5), g1 (6) must be empty and not attacked
            if (!get_bit(occupancies[BOTH],5) && !get_bit(occupancies[BOTH],6)) {
                if (!square_attacked(4, BLACK) && !square_attacked(5, BLACK) && !square_attacked(6, BLACK)) {
                    int move = encode_move(4,6,K,0,0,0,0,1);
                    if (is_legal(move)) add_move(move_list, move);
                }
            }
        }
        if ((castling_rights & 2) && king_sq == 4) { // WQ
            if (!get_bit(occupancies[BOTH],3) && !get_bit(occupancies[BOTH],2)) {
                if (!square_attacked(4, BLACK) && !square_attacked(3, BLACK) && !square_attacked(2, BLACK)) {
                    int move = encode_move(4,2,K,0,0,0,0,1);
                    if (is_legal(move)) add_move(move_list, move);
                }
            }
        }
    } else {
        int king_sq = get_lsb_index(bitboards[k]);
        if ((castling_rights & 4) && king_sq == 60) { // BK
            if (!get_bit(occupancies[BOTH],61) && !get_bit(occupancies[BOTH],62)) {
                if (!square_attacked(60, WHITE) && !square_attacked(61, WHITE) && !square_attacked(62, WHITE)) {
                    int move = encode_move(60,62,k,0,0,0,0,1);
                    if (is_legal(move)) add_move(move_list, move);
                }
            }
        }
        if ((castling_rights & 8) && king_sq == 60) { // BQ
            if (!get_bit(occupancies[BOTH],59) && !get_bit(occupancies[BOTH],58)) {
                if (!square_attacked(60, WHITE) && !square_attacked(59, WHITE) && !square_attacked(58, WHITE)) {
                    int move = encode_move(60,58,k,0,0,0,0,1);
                    if (is_legal(move)) add_move(move_list, move);
                }
            }
        }
    }
}

int Board::get_piece_on_square(int square) const {
    if (!is_valid_square(square)) return -1;
    for (int p = P; p <= k; ++p) if (get_bit(bitboards[p], square)) return p;
    return -1;
}

bool Board::square_attacked(int square, int attacker) const {
    if (!is_valid_square(square)) return false;

    // Pawn attacks
    if (attacker == WHITE) {
        // White pawn on square-7 or square-9 attacks
        if (square-7 >=0 && (square%8) != 0 && get_bit(bitboards[P], square-7)) return true;
        if (square-9 >=0 && (square%8) != 7 && get_bit(bitboards[P], square-9)) return true;
    } else {
        if (square+7 < 64 && (square%8) != 7 && get_bit(bitboards[p], square+7)) return true;
        if (square+9 < 64 && (square%8) != 0 && get_bit(bitboards[p], square+9)) return true;
    }

    // Knights
    U64 knight_attacks = get_knight_attacks(1ULL << square);
    if (attacker == WHITE) { if (knight_attacks & bitboards[N]) return true; }
    else { if (knight_attacks & bitboards[n]) return true; }

    // King
    U64 king_attacks = get_king_attacks(1ULL << square);
    if (attacker == WHITE) { if (king_attacks & bitboards[K]) return true; }
    else { if (king_attacks & bitboards[k]) return true; }

    // Sliding pieces
    U64 rook_like = get_magic_rook_attacks(square, occupancies[BOTH]);
    if (attacker == WHITE) { if (rook_like & (bitboards[R] | bitboards[Q])) return true; }
    else { if (rook_like & (bitboards[r] | bitboards[q])) return true; }

    U64 bishop_like = get_magic_bishop_attacks(square, occupancies[BOTH]);
    if (attacker == WHITE) { if (bishop_like & (bitboards[B] | bitboards[Q])) return true; }
    else { if (bishop_like & (bitboards[b] | bitboards[q])) return true; }

    return false;
}

bool Board::in_check(int color) const {
    int king_sq = -1;
    if (color == WHITE) king_sq = get_lsb_index(bitboards[K]); else king_sq = get_lsb_index(bitboards[k]);
    if (king_sq < 0) return false;
    return square_attacked(king_sq, color == WHITE ? BLACK : WHITE);
}

bool Board::make_move_inplace(int move) {
    int src = get_move_source(move);
    int tgt = get_move_target(move);
    int piece = get_move_piece(move);
    int promoted = get_move_promoted(move);
    int is_capture = get_move_capture(move);
    int is_double = get_move_double(move);
    int is_ep = get_move_enpassant(move);
    int is_castle = get_move_castling(move);

    // Remove source piece
    clear_bit(bitboards[piece], src);

    // Handle captures
    if (is_capture) {
        if (is_ep) {
            // captured pawn is behind the target for white, ahead for black
            if (piece == P) {
                int cap_sq = tgt - 8;
                // remove black pawn at cap_sq
                clear_bit(bitboards[p], cap_sq);
                occupancies[BLACK] &= ~(1ULL << cap_sq);
            } else if (piece == p) {
                int cap_sq = tgt + 8;
                clear_bit(bitboards[P], cap_sq);
                occupancies[WHITE] &= ~(1ULL << cap_sq);
            }
        } else {
            // normal capture: find and remove piece on target
            for (int pp = P; pp <= k; ++pp) {
                if (get_bit(bitboards[pp], tgt)) { clear_bit(bitboards[pp], tgt); break; }
            }
        }
    }

    // Move piece to target (handle promotion)
    if (promoted) {
        // promoted holds enum code (Q or q)
        set_bit(bitboards[promoted], tgt);
    } else {
        set_bit(bitboards[piece], tgt);
    }

    // Castling rook movement
    if (is_castle) {
        if (piece == K) {
            // white king e1->g1 (4->6), move rook h1(7)->f1(5)
            if (src == 4 && tgt == 6) { clear_bit(bitboards[R],7); set_bit(bitboards[R],5); }
            // white long e1->c1 (4->2) rook a1(0)->d1(3)
            if (src == 4 && tgt == 2) { clear_bit(bitboards[R],0); set_bit(bitboards[R],3); }
        } else if (piece == k) {
            if (src == 60 && tgt == 62) { clear_bit(bitboards[r],63); set_bit(bitboards[r],61); }
            if (src == 60 && tgt == 58) { clear_bit(bitboards[r],56); set_bit(bitboards[r],59); }
        }
    }

    // Update occupancies
    occupancies[WHITE] = 0ULL; occupancies[BLACK] = 0ULL;
    for (int i = P; i <= K; ++i) occupancies[WHITE] |= bitboards[i];
    for (int i = p; i <= k; ++i) occupancies[BLACK] |= bitboards[i];
    occupancies[BOTH] = occupancies[WHITE] | occupancies[BLACK];

    // Update en passant square
    if (is_double) {
        if (piece == P) en_passant_square = (src + tgt) / 2;
        else if (piece == p) en_passant_square = (src + tgt) / 2;
    } else {
        en_passant_square = -1;
    }

    // Update castling rights: if king or rooks moved or captured
    if (piece == K) { castling_rights &= ~3; }
    if (piece == k) { castling_rights &= ~12; }
    // rooks
    if (src == 0 || tgt == 0) castling_rights &= ~2; // white queenside rook moved/captured
    if (src == 7 || tgt == 7) castling_rights &= ~1; // white kingside rook
    if (src == 56 || tgt == 56) castling_rights &= ~8; // black queenside
    if (src == 63 || tgt == 63) castling_rights &= ~4; // black kingside

    // Switch side
    side_to_move = (side_to_move == WHITE) ? BLACK : WHITE;

    return true;
}

std::string Board::to_fen() const {
    std::ostringstream out;
    for (int r = 7; r >= 0; --r) {
        int empty = 0;
        for (int f = 0; f < 8; ++f) {
            int sq = r*8 + f;
            int p = get_piece_on_square(sq);
            if (p == -1) { empty++; }
            else {
                if (empty) { out << empty; empty = 0; }
                char ch = "PNBRQKpnbrqk"[p];
                out << ch;
            }
        }
        if (empty) out << empty;
        if (r) out << '/';
    }
    out << ' ' << (side_to_move==WHITE? 'w':'b') << ' ';
    std::string cr = "";
    if (castling_rights & 1) cr += 'K';
    if (castling_rights & 2) cr += 'Q';
    if (castling_rights & 4) cr += 'k';
    if (castling_rights & 8) cr += 'q';
    out << (cr.empty() ? std::string("-") : cr) << ' ';
    if (en_passant_square >= 0) {
        int r = en_passant_square/8, f = en_passant_square%8;
        out << static_cast<char>('a'+f) << static_cast<char>('1'+r) << ' ';
    } else out << "- ";
    out << "0 1";
    return out.str();
}

bool Board::set_fen(const std::string &fen) {
    Board temp;
    temp.reset_board();

    std::istringstream iss(fen);
    std::string piece_placement, active_color, castling, enpassant;
    if (!(iss >> piece_placement >> active_color >> castling >> enpassant)) {
        return false;
    }

    for (int i = 0, rank = 7, file = 0; i < (int)piece_placement.size(); ++i) {
        char ch = piece_placement[i];
        if (ch == '/') {
            rank--; file = 0;
            continue;
        }
        if (std::isdigit(ch)) {
            file += ch - '0';
            continue;
        }

        int sq = rank * 8 + file;
        file++;
        switch (ch) {
            case 'P': set_bit(temp.bitboards[P], sq); temp.occupancies[WHITE] |= 1ULL << sq; break;
            case 'N': set_bit(temp.bitboards[N], sq); temp.occupancies[WHITE] |= 1ULL << sq; break;
            case 'B': set_bit(temp.bitboards[B], sq); temp.occupancies[WHITE] |= 1ULL << sq; break;
            case 'R': set_bit(temp.bitboards[R], sq); temp.occupancies[WHITE] |= 1ULL << sq; break;
            case 'Q': set_bit(temp.bitboards[Q], sq); temp.occupancies[WHITE] |= 1ULL << sq; break;
            case 'K': set_bit(temp.bitboards[K], sq); temp.occupancies[WHITE] |= 1ULL << sq; break;
            case 'p': set_bit(temp.bitboards[p], sq); temp.occupancies[BLACK] |= 1ULL << sq; break;
            case 'n': set_bit(temp.bitboards[n], sq); temp.occupancies[BLACK] |= 1ULL << sq; break;
            case 'b': set_bit(temp.bitboards[b], sq); temp.occupancies[BLACK] |= 1ULL << sq; break;
            case 'r': set_bit(temp.bitboards[r], sq); temp.occupancies[BLACK] |= 1ULL << sq; break;
            case 'q': set_bit(temp.bitboards[q], sq); temp.occupancies[BLACK] |= 1ULL << sq; break;
            case 'k': set_bit(temp.bitboards[k], sq); temp.occupancies[BLACK] |= 1ULL << sq; break;
            default: return false;
        }
    }

    temp.occupancies[BOTH] = temp.occupancies[WHITE] | temp.occupancies[BLACK];
    temp.side_to_move = (active_color == "w") ? WHITE : BLACK;
    temp.castling_rights = 0;
    if (castling.find('K') != std::string::npos) temp.castling_rights |= 1;
    if (castling.find('Q') != std::string::npos) temp.castling_rights |= 2;
    if (castling.find('k') != std::string::npos) temp.castling_rights |= 4;
    if (castling.find('q') != std::string::npos) temp.castling_rights |= 8;

    if (enpassant == "-") {
        temp.en_passant_square = -1;
    } else if (enpassant.size() == 2) {
        int file = enpassant[0] - 'a';
        int rank = enpassant[1] - '1';
        if (file < 0 || file > 7 || rank < 0 || rank > 7) return false;
        temp.en_passant_square = rank * 8 + file;
    } else {
        return false;
    }

    *this = temp;
    return true;
}

int Board::material_score() const {
    int score = 0;
    auto add_material = [&](int piece, int value) {
        score += count_bits(bitboards[piece]) * value;
    };
    add_material(P, 100);
    add_material(N, 320);
    add_material(B, 330);
    add_material(R, 500);
    add_material(Q, 900);
    add_material(p, -100);
    add_material(n, -320);
    add_material(b, -330);
    add_material(r, -500);
    add_material(q, -900);
    return score;
}

void init_magic_tables() {
    static std::once_flag tables_initialized;
    std::call_once(tables_initialized, [] {
    for (int square = 0; square < 64; square++) {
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
            if (magic_index >= 0 && magic_index < 4096) {
                rook_attacks[square][magic_index] = true_attacks;
            }
        }
        
        // 3. Init Bishop Attacks
        int bishop_bits = count_bits(bishop_masks[square]);
        int bishop_indices = (1 << bishop_bits); 
        for (int index = 0; index < bishop_indices; index++) {
            U64 blockers = set_occupancy(index, bishop_bits, bishop_masks[square]);
            U64 true_attacks = bishop_attacks_on_the_fly(square, blockers);
            int magic_index = (int)((blockers * bishop_magic_numbers[square]) >> (64 - bishop_bits));
            if (magic_index >= 0 && magic_index < 512) {
                bishop_attacks[square][magic_index] = true_attacks;
            }
        }
    }
    });
}
