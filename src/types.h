#pragma once

#include <cstdint>

enum Color : int {
    WHITE    = 0,
    BLACK    = 1,
    NO_COLOR = 2
};

enum Piece : int {
    PAWN     = 0,
    KNIGHT   = 1,
    BISHOP   = 2,
    ROOK     = 3,
    QUEEN    = 4,
    KING     = 5,
    NO_PIECE = 6
};

enum CastlingRights {
    CASTLE_WK = 1,
    CASTLE_WQ = 2,
    CASTLE_BK = 4,
    CASTLE_BQ = 8
};

using i8  = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;
using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

using Bitboard = uint64_t;
using Move     = uint16_t;

inline Color operator^(Color c, int x) { return Color(int(c) ^ x); }
