#include "board.h"

#include <random>

u64 ZP[2][6][64];
u64 Z_CASTLE[16];
u64 Z_EP[8];
u64 Z_STM;

static u64 rnd() {
    static std::mt19937_64 gen(0x9E3779B97F4A7C15ULL);
    return gen();
}

void zobrist_init() {
    for (int c = 0; c < 2; c++)
        for (int p = 0; p < 6; p++)
            for (int sq = 0; sq < 64; sq++)
                ZP[c][p][sq] = rnd();

    for (int i = 0; i < 16; i++)
        Z_CASTLE[i] = rnd();

    for (int i = 0; i < 8; i++)
        Z_EP[i] = rnd();

    Z_STM = rnd();
}

u64 compute_hash(const Board& pos) {
    u64 h = 0;

    // pieces
    for (int c = 0; c < 2; c++)
        for (int p = 0; p < 6; p++)
        {
            Bitboard bb = pos.pieceBB[c][p];
            while (bb)
            {
                int sq = pop_lsb_index(bb);
                h ^= ZP[c][p][sq];
            }
        }

    // castling
    h ^= Z_CASTLE[pos.castling];

    // en passant
    if (pos.epSquare != -1)
        h ^= Z_EP[pos.epSquare & 7];

    // side to move
    if (pos.stm == BLACK)
        h ^= Z_STM;

    return h;
}
