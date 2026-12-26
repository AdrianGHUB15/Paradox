#include "search.h"
#include "tt.h"

#include <algorithm>
#include <cstring>
#include <new>

static TTCluster* TT     = nullptr;
static size_t     TTSize = 0;

static u32 tt_signature(u64 key) { return static_cast<u32>(key >> 32); }

static u32 get_signature(const TTCluster& cluster, int index) { return cluster.keys[index]; }

static void set_signature(TTCluster& cluster, int index, u32 signature) {
    cluster.keys[index] = signature;
}

static constexpr u8 TT_QS_BIT    = 0x80;
static constexpr u8 TT_FLAG_MASK = 0x03;

static int score_to_tt(int score, int ply) {
    if (score >= MATE - 1000)
        return score + ply;

    if (score <= -MATE + 1000)
        return score - ply;

    return score;
}

static int score_from_tt(int score, int ply) {
    if (score >= MATE - 1000)
        return score - ply;

    if (score <= -MATE + 1000)
        return score + ply;

    return score;
}

static size_t tt_index(u64 key) { return key & (TTSize - 1); }

void tt_init(std::size_t megabytes) {
    delete[] TT;

    TT     = nullptr;
    TTSize = 0;

    if (megabytes == 0)
        return;

    size_t bytes    = megabytes * 1024ULL * 1024ULL;
    size_t clusters = bytes / sizeof(TTCluster);

    size_t size = 1;
    while ((size << 1) <= clusters)
        size <<= 1;

    TT     = new TTCluster[size];
    TTSize = size;

    tt_clear();
}

void tt_clear() {
    if (!TT || TTSize == 0)
        return;

    std::memset(TT, 0, TTSize * sizeof(TTCluster));
}

Move tt_get_move(u64 key) {
    if (!TT || TTSize == 0)
        return 0;

    TTCluster& cluster   = TT[tt_index(key)];
    u32        signature = tt_signature(key);

    for (int i = 0; i < 3; ++i)
        if (get_signature(cluster, i) == signature && cluster.entries[i].depth != 0)
            return cluster.entries[i].bestMove;

    return 0;
}

bool tt_probe(u64 key, int depth, int ply, int alpha, int beta, int& score, Move& bestMove) {

    bestMove = 0;

    if (!TT || TTSize == 0)
        return false;

    TTCluster& cluster   = TT[tt_index(key)];
    u32        signature = tt_signature(key);

    for (int i = 0; i < 3; ++i)
    {
        TTEntry& entry = cluster.entries[i];

        if (entry.depth == 0 || get_signature(cluster, i) != signature)
            continue;

        if (entry.genBound & TT_QS_BIT)
            continue;

        bestMove = entry.bestMove;

        if (entry.depth < depth)
            return false;

        int ttScore = score_from_tt(entry.score, ply);

        switch (static_cast<TTFlag>(entry.genBound & TT_FLAG_MASK))
        {
        case TT_EXACT :
            score = ttScore;
            return true;

        case TT_LOWER :
            if (ttScore >= beta)
            {
                score = ttScore;
                return true;
            }
            break;

        case TT_UPPER :
            if (ttScore <= alpha)
            {
                score = ttScore;
                return true;
            }
            break;
        }
    }

    return false;
}

void tt_store(u64 key, int depth, int ply, int score, TTFlag flag, Move bestMove) {

    if (!TT || TTSize == 0)
        return;

    TTCluster& cluster   = TT[tt_index(key)];
    u32        signature = tt_signature(key);

    int replacement  = 0;
    int weakestDepth = 256;

    // Prefer an existing matching entry.
    for (int i = 0; i < 3; ++i)
    {
        TTEntry& entry = cluster.entries[i];

        if (entry.depth != 0 && get_signature(cluster, i) == signature)
        {

            if (!(entry.genBound & TT_QS_BIT) && entry.depth > depth && flag != TT_EXACT)
                return;

            replacement = i;
            goto store;
        }
    }

    // Prefer an empty slot.
    for (int i = 0; i < 3; ++i)
    {
        if (cluster.entries[i].depth == 0)
        {
            replacement = i;
            goto store;
        }
    }

    // Otherwise replace the shallowest entry.
    for (int i = 0; i < 3; ++i)
    {
        int entryDepth = cluster.entries[i].depth;

        if (entryDepth < weakestDepth)
        {
            weakestDepth = entryDepth;
            replacement  = i;
        }
    }

store:
    TTEntry& entry = cluster.entries[replacement];

    set_signature(cluster, replacement, signature);

    entry.depth    = static_cast<u8>(std::clamp(depth, 1, 255));
    entry.genBound = static_cast<u8>(flag);
    entry.score    = static_cast<i16>(score_to_tt(score, ply));
    entry.bestMove = bestMove;
}

u16 tt_hashfull() {
    if (!TT || TTSize == 0)
        return 0;

    size_t sample = std::min(TTSize, size_t(333));
    size_t used   = 0;

    for (size_t i = 0; i < sample; ++i)
    {
        for (int j = 0; j < 3; ++j)
            if (TT[i].entries[j].depth != 0)
                ++used;
    }

    return static_cast<u16>((used * 1000) / (sample * 3));
}

bool tt_probe_qs(u64 key, int ply, int alpha, int beta, int& score, Move& bestMove) {

    bestMove = 0;

    if (!TT || TTSize == 0)
        return false;

    TTCluster& cluster   = TT[tt_index(key)];
    u32        signature = tt_signature(key);

    for (int i = 0; i < 3; ++i)
    {
        TTEntry& entry = cluster.entries[i];

        if (entry.depth == 0 || get_signature(cluster, i) != signature
            || !(entry.genBound & TT_QS_BIT))
            continue;

        bestMove = entry.bestMove;

        int ttScore = score_from_tt(entry.score, ply);

        switch (static_cast<TTFlag>(entry.genBound & TT_FLAG_MASK))
        {
        case TT_EXACT :
            score = ttScore;
            return true;

        case TT_LOWER :
            if (ttScore >= beta)
            {
                score = ttScore;
                return true;
            }
            break;

        case TT_UPPER :
            if (ttScore <= alpha)
            {
                score = ttScore;
                return true;
            }
            break;
        }
    }

    return false;
}

void tt_store_qs(u64 key, int ply, int score, TTFlag flag, Move bestMove) {

    if (!TT || TTSize == 0)
        return;

    TTCluster& cluster   = TT[tt_index(key)];
    u32        signature = tt_signature(key);

    int replacement = -1;

    // Prefer an existing QS entry for this position.
    for (int i = 0; i < 3; ++i)
    {
        TTEntry& entry = cluster.entries[i];

        if (entry.depth != 0 && get_signature(cluster, i) == signature
            && (entry.genBound & TT_QS_BIT))
        {
            replacement = i;
            break;
        }
    }

    // Otherwise use an empty slot.
    if (replacement == -1)
    {
        for (int i = 0; i < 3; ++i)
        {
            if (cluster.entries[i].depth == 0)
            {
                replacement = i;
                break;
            }
        }
    }

    // Never evict a main-search entry just for a QS result.
    if (replacement == -1)
        return;

    TTEntry& entry = cluster.entries[replacement];

    set_signature(cluster, replacement, signature);

    entry.depth    = 1;
    entry.genBound = TT_QS_BIT | static_cast<u8>(flag);
    entry.score    = static_cast<i16>(score_to_tt(score, ply));
    entry.bestMove = bestMove;
}