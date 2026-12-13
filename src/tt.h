#pragma once

#include "move.h"

#include <cstddef>
#include <cstdint>

enum TTFlag : uint8_t {
    TT_NONE,
    TT_UPPER,
    TT_LOWER,
    TT_EXACT = TT_UPPER | TT_LOWER
};

struct TTEntry {
    uint64_t key;
    int16_t  score;
    uint8_t  depth;
    Move     bestMove;
    TTFlag   flag;
    bool     pv;
};
int  tt_score_from_tt(int score, int ply);

void tt_init(std::size_t megabytes);
void tt_clear();
bool tt_probe(uint64_t key, int depth, int ply, int alpha, int beta, int& score, Move& bestMove);

void tt_store(uint64_t key, int depth, int ply, int score, TTFlag flag, Move bestMove, bool pv);

bool tt_get_entry(uint64_t key, int& depth, int& score, TTFlag& flag, Move& bestMove, bool& pv);

Move tt_get_move(uint64_t key);

uint16_t tt_hashfull();