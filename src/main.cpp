#include <iostream>
#include "board.h"
#include "operation.h" // Needed for get_bit

// Helper function to print a single raw bitboard (using 1s and 0s)
void print_bitboard(U64 bitboard) {
    std::cout << "\n";
    for (int rank = 7; rank >= 0; --rank) {
        std::cout << rank + 1 << "  ";
        for (int file = 0; file < 8; ++file) {
            int square = rank * 8 + file;
            std::cout << (get_bit(bitboard, square) ? "1 " : ". ");
        }
        std::cout << "\n";
    }
    std::cout << "\n   a b c d e f g h\n\n";
}

std::string square_to_algebraic(int square) {
    if (!is_valid_square(square)) {
        return "--";
    }

    std::string files = "abcdefgh";
    std::string ranks = "12345678";
    
    int f = square % 8;
    int r = square / 8;
    
    return std::string(1, files[f]) + std::string(1, ranks[r]);
}

void print_bb(U64 bb) {
    for (int rank = 7; rank >= 0; rank--) {
        std::cout << rank + 1 << "  ";
        for (int file = 0; file < 8; file++) {
            int sq = rank * 8 + file;
            if ((bb >> sq) & 1) std::cout << "1 ";
            else std::cout << ". ";
        }
        std::cout << std::endl;
    }
    std::cout << "\n   a b c d e f g h\n\n";
}

int main(){
    std::cout << "--- CHESS ENGINE DIAGNOSTIC ---" << std::endl;

    // 1. INITIALIZE
    init_magic_tables();

    // 2. MEMORY ADDRESS TEST
    // This proves if main.cpp and board.cpp are sharing the same array
    std::cout << "Memory Address of rook_attacks: " << (void*)&rook_attacks[27][0] << std::endl;

    // 3. DIRECT GLOBAL TABLE TEST
    // We check square 27 (d4) with 0 blockers (index 0)
    U64 d4_rook_raw = rook_attacks[27][0];
    std::cout << "Raw Data at rook_attacks[27][0]: " << d4_rook_raw << std::endl;
    
    if (d4_rook_raw == 0) {
        std::cout << "!! ALERT: Global table is empty in main.cpp. Check 'extern' usage !!" << std::endl;
    } else {
        std::cout << "SUCCESS: Global table contains data. Printing Rook North/South/East/West Ray:" << std::endl;
        print_bb(d4_rook_raw);
    }

    // 4. FULL ENGINE TEST (The Queen)
    Board board;
    // Clear everything
    for (int i = 0; i < 12; i++) board.bitboards[i] = 0ULL;
    for (int i = 0; i < 3; i++) board.occupancies[i] = 0ULL;
    
    // Set White Queen on d4 (27)
    set_bit(board.bitboards[Q], 27);
    board.occupancies[WHITE] |= (1ULL << 27);
    board.occupancies[BOTH] |= (1ULL << 27);
    board.side_to_move = WHITE;

    MoveList move_list;
    board.generate_moves(&move_list);

    std::cout << "Engine Results: Generated " << move_list.count << " moves for Queen on d4." << std::endl;

    // List first 5 moves for verification
    for (int i = 0; i < (move_list.count > 5 ? 5 : move_list.count); i++) {
        int m = move_list.moves[i];
        std::cout << "Move " << i + 1 << ": " << get_move_source(m) << " -> " << get_move_target(m) << std::endl;
    }

    return 0;

}
