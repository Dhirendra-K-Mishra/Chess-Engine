#ifndef OPERATION_H
#define OPERATION_H

#include <cstdint>

typedef uint64_t U64;

inline constexpr bool is_valid_square(int square) {
    return square >= 0 && square < 64;
}

inline void set_bit(U64 &bitboard, int square) {
    if (is_valid_square(square)) {
        bitboard |= (1ULL << square);
    }
}

inline void clear_bit(U64 &bitboard, int square) {
    if (is_valid_square(square)) {
        bitboard &= ~(1ULL << square);
    }
}

inline bool get_bit(U64 bitboard, int square) {
    return is_valid_square(square) && (bitboard & (1ULL << square)) != 0;
}


inline int count_bits(U64 bitboard) {
    return __builtin_popcountll(bitboard);
}

inline int get_lsb_index(U64 bitboard) {
    if (bitboard == 0) return -1;
    return __builtin_ctzll(bitboard);
}

inline unsigned int state = 1804289383;

// Generate a random 32-bit integer
inline unsigned int get_random_U32_number() {
    unsigned int number = state;
    number ^= number << 13;
    number ^= number >> 17;
    number ^= number << 5;
    state = number;
    return number;
}

// Generate a random 64-bit integer
inline U64 get_random_U64_number() {
    U64 n1, n2, n3, n4;
    n1 = (U64)(get_random_U32_number()) & 0xFFFF;
    n2 = (U64)(get_random_U32_number()) & 0xFFFF;
    n3 = (U64)(get_random_U32_number()) & 0xFFFF;
    n4 = (U64)(get_random_U32_number()) & 0xFFFF;
    return n1 | (n2 << 16) | (n3 << 32) | (n4 << 48);
}

// Generate a random 64-bit integer with very few 1s
inline U64 get_magic_number_candidate() {
    return get_random_U64_number() & get_random_U64_number() & get_random_U64_number();
}

#endif
