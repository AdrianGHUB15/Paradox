#include "bitboard.h"

// Global attack tables
Bitboard KNIGHT_ATTACKS[64];
Bitboard KING_ATTACKS[64];
Bitboard PAWN_ATTACKS[2][64];
Bitboard RAYS[64][8];

Bitboard PAWN_PUSH[2][64];
Bitboard PAWN_PUSH2[2][64];
Bitboard bishopMasks[64];
Bitboard rookMasks[64];

Bitboard bishopAttacks[64][512];
Bitboard rookAttacks[64][4096];

// Knight attacks
const int DIRS[8] = {
    8,   // North
   -8,   // South
    1,   // East
   -1,   // West
    9,   // North East
    7,   // North West
   -7,   // South East
   -9    // South West
};


static Bitboard knight_from(int sq) {
    Bitboard b = 1ULL << sq;

    const Bitboard notAFile = 0xfefefefefefefefeULL;
    const Bitboard notHFile = 0x7f7f7f7f7f7f7f7fULL;
    const Bitboard notABFile = 0xfcfcfcfcfcfcfcfcULL;
    const Bitboard notGHFile = 0x3f3f3f3f3f3f3f3fULL;

    return
        ((b << 17) & notAFile) |
        ((b << 15) & notHFile) |
        ((b << 10) & notABFile) |
        ((b << 6) & notGHFile) |
        ((b >> 17) & notHFile) |
        ((b >> 15) & notAFile) |
        ((b >> 10) & notGHFile) |
        ((b >> 6) & notABFile);
}

// King attacks
static Bitboard king_from(int sq) {
    Bitboard bb = 0;
    int r = sq >> 3;
    int f = sq & 7;

    for (int dr = -1; dr <= 1; dr++) {
        for (int df = -1; df <= 1; df++) {
            if (dr == 0 && df == 0) continue;

            int nr = r + dr;
            int nf = f + df;

            if ((unsigned)nr < 8u && (unsigned)nf < 8u)
                bb |= 1ULL << (nr * 8 + nf);
        }
    }

    return bb;
}

// Pawn attacks
static Bitboard pawn_from(Color c, int sq) {
    Bitboard bb = 0;
    int r = sq >> 3;
    int f = sq & 7;

    int nr = r + (c == WHITE ? 1 : -1);

    if ((unsigned)nr < 8u) {
        if (f > 0) bb |= 1ULL << (nr * 8 + (f - 1));
        if (f < 7) bb |= 1ULL << (nr * 8 + (f + 1));
    }

    return bb;
}

// Bishop sliding attacks
Bitboard attacks_bishop(int sq, Bitboard occ) {
    Bitboard bb = 0;
    int r = sq >> 3;
    int f = sq & 7;

    auto add = [&](int nr, int nf) {
        int s = nr * 8 + nf;
        bb |= 1ULL << s;
        return (occ >> s) & 1ULL;  // stop if occupied
        };

    // NE
    for (int nr = r + 1, nf = f + 1; nr < 8 && nf < 8; nr++, nf++)
        if (add(nr, nf)) break;

    // NW
    for (int nr = r + 1, nf = f - 1; nr < 8 && nf >= 0; nr++, nf--)
        if (add(nr, nf)) break;

    // SE
    for (int nr = r - 1, nf = f + 1; nr >= 0 && nf < 8; nr--, nf++)
        if (add(nr, nf)) break;

    // SW
    for (int nr = r - 1, nf = f - 1; nr >= 0 && nf >= 0; nr--, nf--)
        if (add(nr, nf)) break;

    return bb;
}


// Rook sliding attacks
Bitboard attacks_rook(int sq, Bitboard occ) {
    Bitboard bb = 0;
    int r = sq >> 3;
    int f = sq & 7;

    auto add = [&](int nr, int nf) {
        int s = nr * 8 + nf;
        bb |= 1ULL << s;
        return (occ >> s) & 1ULL;
        };

    // North
    for (int nr = r + 1; nr < 8; nr++)
        if (add(nr, f)) break;

    // South
    for (int nr = r - 1; nr >= 0; nr--)
        if (add(nr, f)) break;

    // East
    for (int nf = f + 1; nf < 8; nf++)
        if (add(r, nf)) break;

    // West
    for (int nf = f - 1; nf >= 0; nf--)
        if (add(r, nf)) break;

    return bb;
}
Bitboard file_mask[8];
Bitboard rank_mask[8];
Bitboard adjacent_files_mask[8];
Bitboard passed_mask[2][64];

void init_bitboards() {
    for (int sq = 0; sq < 64; sq++) {
        KNIGHT_ATTACKS[sq] = knight_from(sq);
        KING_ATTACKS[sq] = king_from(sq);
        PAWN_ATTACKS[WHITE][sq] = pawn_from(WHITE, sq);
        PAWN_ATTACKS[BLACK][sq] = pawn_from(BLACK, sq);
    }

    // Pawn push masks
    for (int sq = 0; sq < 64; sq++) {
        int r = sq >> 3;

        // White single push
        if (r < 7)
            PAWN_PUSH[WHITE][sq] = 1ULL << (sq + 8);
        else
            PAWN_PUSH[WHITE][sq] = 0;

        // Black single push
        if (r > 0)
            PAWN_PUSH[BLACK][sq] = 1ULL << (sq - 8);
        else
            PAWN_PUSH[BLACK][sq] = 0;

        // White double push
        if (r == 1)
            PAWN_PUSH2[WHITE][sq] = 1ULL << (sq + 16);
        else
            PAWN_PUSH2[WHITE][sq] = 0;

        // Black double push
        if (r == 6)
            PAWN_PUSH2[BLACK][sq] = 1ULL << (sq - 16);
        else
            PAWN_PUSH2[BLACK][sq] = 0;
    }

   // Sliding rays
    for (int sq = 0; sq < 64; sq++) {
        int f0 = sq & 7;

        for (int d = 0; d < 8; d++) {
            Bitboard ray = 0;
            int step = DIRS[d];
            int s = sq + step;
            int prevFile = f0;

            while (s >= 0 && s < 64) {
                int f = s & 7;

                // stop on wrap (e.g. from h‑file to a‑file)
                int df = f - prevFile;
                if (df > 1 || df < -1)
                    break;


                ray |= 1ULL << s;
                prevFile = f;
                s += step;
            }

            RAYS[sq][d] = ray;
        }
    }

    // Files
    for (int f = 0; f < 8; ++f) {
        Bitboard bb = 0;
        for (int r = 0; r < 8; ++r)
            bb |= 1ULL << (r * 8 + f);
        file_mask[f] = bb;
    }

    // ranks
    for (int r = 0; r < 8; ++r) {
        Bitboard bb = 0;
        for (int f = 0; f < 8; ++f)
            bb |= 1ULL << (r * 8 + f);
        rank_mask[r] = bb;
    }

    // adjacent files
    for (int f = 0; f < 8; ++f) {
        Bitboard bb = 0;
        if (f > 0)     bb |= file_mask[f - 1];
        if (f < 7)     bb |= file_mask[f + 1];
        adjacent_files_mask[f] = bb;
    }

    // passed pawn masks
    for (int sq = 0; sq < 64; ++sq) {
        int file = sq & 7;
        int rank = sq >> 3;

        passed_mask[WHITE][sq] = 0;
        for (int r = rank + 1; r < 8; ++r)
            passed_mask[WHITE][sq] |= (adjacent_files_mask[file] | file_mask[file]) & rank_mask[r];

        passed_mask[BLACK][sq] = 0;
        for (int r = rank - 1; r >= 0; --r)
            passed_mask[BLACK][sq] |= (adjacent_files_mask[file] | file_mask[file]) & rank_mask[r];
    }
    init_magics();
}

// Magic helpers
Bitboard mask_rook(int sq) {
    Bitboard bb = 0;
    int r = sq >> 3;
    int f = sq & 7;

    for (int nr = r + 1; nr < 7; nr++) bb |= 1ULL << (nr * 8 + f);
    for (int nr = r - 1; nr > 0; nr--) bb |= 1ULL << (nr * 8 + f);
    for (int nf = f + 1; nf < 7; nf++) bb |= 1ULL << (r * 8 + nf);
    for (int nf = f - 1; nf > 0; nf--) bb |= 1ULL << (r * 8 + nf);

    return bb;
}

Bitboard mask_bishop(int sq) {
    Bitboard bb = 0;
    int r = sq >> 3;
    int f = sq & 7;

    for (int nr = r + 1, nf = f + 1; nr < 7 && nf < 7; nr++, nf++)
        bb |= 1ULL << (nr * 8 + nf);

    for (int nr = r + 1, nf = f - 1; nr < 7 && nf > 0; nr++, nf--)
        bb |= 1ULL << (nr * 8 + nf);

    for (int nr = r - 1, nf = f + 1; nr > 0 && nf < 7; nr--, nf++)
        bb |= 1ULL << (nr * 8 + nf);

    for (int nr = r - 1, nf = f - 1; nr > 0 && nf > 0; nr--, nf--)
        bb |= 1ULL << (nr * 8 + nf);

    return bb;
}

Bitboard index_to_occ(int index, Bitboard mask) {
    Bitboard occ = 0;
    int bits = popcount(mask);

    for (int i = 0; i < bits; i++) {
        int sq = lsb(mask);
        mask &= mask - 1;
        if (index & (1 << i))
            occ |= 1ULL << sq;
    }

    return occ;
}

// Global magic data
Bitboard bishopMagics[64] = {
    0x300a2c9123fa0200ULL,
    0x158988188423ff81ULL,
    0x023041114bfc0010ULL,
    0x00082053fb000000ULL,
    0x00038ee0c403090cULL,
    0x0010a2207fa0a260ULL,
    0x4b020910487f8488ULL,
    0x0120802801127fc0ULL,
    0x005240229949a7f2ULL,
    0x0084822229c103ffULL,
    0x00005024404bfc24ULL,
    0x0000482063f80220ULL,
    0x0208040ce1560024ULL,
    0x90060121607f0a60ULL,
    0x20a011041044ffc0ULL,
    0x2a38110c487fe800ULL,
    0x0240085082524ff1ULL,
    0x1844000883442ff0ULL,
    0x05040018204401fcULL,
    0x144400080423fe80ULL,
    0x010c0006031c2601ULL,
    0x2000600030bfe100ULL,
    0x0021060054103fc0ULL,
    0x0101c04182183ffcULL,
    0x006020080f057f80ULL,
    0x0012100409102ff0ULL,
    0x20088800101047f8ULL,
    0x0023828008020012ULL,
    0x2909840081806022ULL,
    0x0008060009d0bfc4ULL,
    0x00080082d2221fc4ULL,
    0x18150200c1126fe8ULL,
    0x401fe84100085000ULL,
    0x080feb4285062608ULL,
    0x8007f81410c80040ULL,
    0x0021220080580381ULL,
    0x544001e088220080ULL,
    0x0c1f991500021000ULL,
    0x001fb44254140201ULL,
    0x090fe51208204200ULL,
    0x240ff0a468802402ULL,
    0x0087fa1221501000ULL,
    0x208bfc0c04000600ULL,
    0x000003fd18084401ULL,
    0x02c0098500b00400ULL,
    0x00c01fea04104080ULL,
    0x403f864224100201ULL,
    0x001fe82048700101ULL,
    0x8227fd13c5844006ULL,
    0x0087fe4808182468ULL,
    0x210007fc58242800ULL,
    0x10100003f0a46060ULL,
    0x0000407f03044000ULL,
    0x40007f02b043a080ULL,
    0x207fe02822207200ULL,
    0x003fc2244049a622ULL,
    0x3107ff040a200400ULL,
    0x100513fc1411d902ULL,
    0x20804003fc10a440ULL,
    0x8000011003f45240ULL,
    0x00006c087f068180ULL,
    0x0001807f04c15220ULL,
    0x04003fa008421486ULL,
    0x49400fe8008a2843ULL
};

Bitboard rookMagics[64] = {
    0x0210080810204080ULL,
    0x0c20100808102100ULL,
    0x0e20008404081020ULL,
    0x6210021102020408ULL,
    0x020003a004900600ULL,
    0x8200081291818200ULL,
    0x1440204040810204ULL,
    0x0210081010204081ULL,
    0x0044201010204080ULL,
    0xc20040100424241cULL,
    0x08020018822a0230ULL,
    0x00020022400a0a06ULL,
    0x045a001a12020408ULL,
    0x0408404022010102ULL,
    0x0008404080810204ULL,
    0x0082101020204081ULL,
    0x0504622010102040ULL,
    0x00080a2010102040ULL,
    0x000202001a25d080ULL,
    0xa00202000c442428ULL,
    0x0098004040040200ULL,
    0x0024004040020100ULL,
    0x0200c92129000a00ULL,
    0x0000020000545431ULL,
    0x4180046220101020ULL,
    0x8008042620101020ULL,
    0x0003f10100462000ULL,
    0x360dc20200102239ULL,
    0x4000110100080005ULL,
    0x400c010040400200ULL,
    0x0100100400128a8bULL,
    0x2803001100228bcaULL,
    0x004080010108040cULL,
    0x0010102016402140ULL,
    0x1004f30049002000ULL,
    0x000300f925001000ULL,
    0x044e718d01000801ULL,
    0x243d009e29001400ULL,
    0x00000f220c00a830ULL,
    0xc2c483d082000b24ULL,
    0x0840402818043000ULL,
    0x0020201010304000ULL,
    0x0003748200220040ULL,
    0x0006060d400a0020ULL,
    0x00800a000c1a0020ULL,
    0x00c4000201004040ULL,
    0x2100040384838012ULL,
    0x0200a8a8c1a2000cULL,
    0x0200a20098502a00ULL,
    0x0240c0be08502200ULL,
    0x400052804e1a0200ULL,
    0x1010100e0022aa00ULL,
    0x8802020408121200ULL,
    0x0004000500060300ULL,
    0x90008081024b3080ULL,
    0x0104202040904820ULL,
    0x100051004e141822ULL,
    0x80001e0021004c72ULL,
    0x00000e001180232aULL,
    0x0002020408102222ULL,
    0x00d80009000a0311ULL,
    0x00400a0009829186ULL,
    0x0000019001781094ULL,
    0x1010005c0061270aULL
};

int bishopShifts[64] = {
    0x3a, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3a,
    0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b,
    0x3b, 0x3b, 0x39, 0x39, 0x39, 0x39, 0x3b, 0x3b,
    0x3b, 0x3b, 0x39, 0x37, 0x37, 0x39, 0x3b, 0x3b,
    0x3b, 0x3b, 0x39, 0x37, 0x37, 0x39, 0x3b, 0x3b,
    0x3b, 0x3b, 0x39, 0x39, 0x39, 0x39, 0x3b, 0x3b,
    0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b,
    0x3a, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3b, 0x3a,
};

int rookShifts[64] = {
    0x34, 0x35, 0x35, 0x35, 0x35, 0x35, 0x35, 0x34,
    0x35, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x35,
    0x35, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x35,
    0x35, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x35,
    0x35, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x35,
    0x35, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x35,
    0x35, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x35,
    0x34, 0x35, 0x35, 0x35, 0x35, 0x35, 0x35, 0x34,
};

// init_magics
void init_magics() {
    // 1. Build masks
    for (int sq = 0; sq < 64; sq++) {
        bishopMasks[sq] = mask_bishop(sq);
        rookMasks[sq] = mask_rook(sq);
    }

    // 2. Build bishop attack tables
    for (int sq = 0; sq < 64; sq++) {
        Bitboard mask = bishopMasks[sq];
        int shift = bishopShifts[sq];
        int size = 1 << (64 - shift);

        for (int idx = 0; idx < size; idx++) {
            Bitboard occ = index_to_occ(idx, mask);
            Bitboard attacks = attacks_bishop(sq, occ);
            uint32_t magicIndex = (uint32_t)(((occ & bishopMasks[sq]) * bishopMagics[sq]) >> bishopShifts[sq]);
            bishopAttacks[sq][magicIndex] = attacks;
        }
    }

    // 3. Build rook attack tables
    for (int sq = 0; sq < 64; sq++) {
        Bitboard mask = rookMasks[sq];
        int shift = rookShifts[sq];
        int size = 1 << (64 - shift);

        for (int idx = 0; idx < size; idx++) {
            Bitboard occ = index_to_occ(idx, mask);
            Bitboard attacks = attacks_rook(sq, occ);
            uint32_t magicIndex = (uint32_t)(((occ & rookMasks[sq]) * rookMagics[sq]) >> rookShifts[sq]);
            rookAttacks[sq][magicIndex] = attacks;
        }
    }
}