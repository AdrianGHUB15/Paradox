#pragma once

#include <cstdint>

class Board;

extern u64 ZP[2][6][64];
extern u64 Z_CASTLE[16];
extern u64 Z_EP[8];
extern u64 Z_STM;

void zobrist_init();
u64  compute_hash(const Board& pos);