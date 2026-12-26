#pragma once

#include "move.h"

#include <cstddef>
#include <cstdint>

enum TTFlag : u8 {
    TT_EXACT = 0,
    TT_LOWER = 1,
    TT_UPPER = 2
};

struct TTEntry {
    u8   depth;
    u8   genBound;
    Move bestMove;
    i16  score;
};

struct TTCluster {
    TTEntry entries[3];
    u32     keys[3];
};

void tt_init(std::size_t megabytes);
void tt_clear();
void tt_store(u64 key, int depth, int ply, int score, TTFlag flag, Move bestMove);
void tt_store_qs(u64 key, int ply, int score, TTFlag flag, Move bestMove);

bool tt_probe(u64 key, int depth, int ply, int alpha, int beta, int& score, Move& bestMove);
bool tt_probe_qs(u64 key, int ply, int alpha, int beta, int& score, Move& bestMove);

Move tt_get_move(u64 key);

u16 tt_hashfull();