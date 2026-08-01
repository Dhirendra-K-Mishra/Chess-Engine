#include <iostream>
#include <string>
#include <sstream>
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

    const std::string files = "abcdefgh";
    const std::string ranks = "12345678";
    int f = square % 8;
    int r = square / 8;
    return std::string(1, files[f]) + std::string(1, ranks[r]);
}

int algebraic_to_square(const std::string &alg) {
    if (alg.size() != 2) return -1;
    int file = alg[0] - 'a';
    int rank = alg[1] - '1';
    if (file < 0 || file > 7 || rank < 0 || rank > 7) return -1;
    return rank * 8 + file;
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

std::string move_to_coord(int move) {
    std::string coord = square_to_algebraic(get_move_source(move)) + square_to_algebraic(get_move_target(move));
    int promoted = get_move_promoted(move);
    if (promoted) {
        coord.push_back(" PNBRQKpnbrqk"[promoted]);
    }
    return coord;
}

bool parse_move_string(const std::string &move_str, int &source, int &target) {
    if (move_str.size() < 4) return false;
    source = algebraic_to_square(move_str.substr(0, 2));
    target = algebraic_to_square(move_str.substr(2, 2));
    return source >= 0 && target >= 0;
}

int main() {
    init_magic_tables();

    Board board;
    std::string line;

    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;

        if (line.rfind("position ", 0) == 0) {
            std::string fen = line.substr(9);
            if (fen.empty() || fen == "startpos") {
                board.reset_board();
                std::cout << "ok" << std::endl;
                continue;
            }
            if (board.set_fen(fen)) {
                std::cout << "ok" << std::endl;
            } else {
                std::cout << "error invalid fen" << std::endl;
            }
        } else if (line.rfind("go", 0) == 0) {
            MoveList moves;
            board.generate_moves(&moves);
            if (moves.count == 0) {
                std::cout << "bestmove 0000" << std::endl;
            } else {
                std::cout << "bestmove " << move_to_coord(moves.moves[0]) << std::endl;
            }
        } else if (line.rfind("eval", 0) == 0) {
            std::cout << board.material_score() << std::endl;
        } else if (line.rfind("fen", 0) == 0) {
            std::cout << board.to_fen() << std::endl;
        } else if (line.rfind("moves", 0) == 0) {
            MoveList moves;
            board.generate_moves(&moves);
            for (int i = 0; i < moves.count; ++i) {
                if (i) std::cout << ' ';
                std::cout << move_to_coord(moves.moves[i]);
            }
            std::cout << std::endl;
        } else if (line.rfind("status", 0) == 0) {
            MoveList moves;
            board.generate_moves(&moves);
            bool in_check_flag = board.in_check(board.side_to_move);
            if (moves.count == 0) {
                if (in_check_flag) std::cout << "state checkmate";
                else std::cout << "state stalemate";
            } else if (in_check_flag) {
                std::cout << "state check";
            } else {
                std::cout << "state ok";
            }
            std::cout << " turn " << (board.side_to_move == WHITE ? 'w' : 'b') << std::endl;
        } else if (line.rfind("make ", 0) == 0) {
            std::string move_str = line.substr(5);
            int source, target;
            if (!parse_move_string(move_str, source, target)) {
                std::cout << "error invalid move" << std::endl;
                continue;
            }
            MoveList moves;
            board.generate_moves(&moves);
            bool found = false;
            for (int i = 0; i < moves.count; ++i) {
                int m = moves.moves[i];
                if (get_move_source(m) == source && get_move_target(m) == target) {
                    board.make_move_inplace(m);
                    found = true;
                    break;
                }
            }
            std::cout << (found ? "ok" : "error invalid move") << std::endl;
        } else if (line == "quit" || line == "exit") {
            break;
        } else {
            std::cout << "unknown command" << std::endl;
        }
    }

    return 0;
}
