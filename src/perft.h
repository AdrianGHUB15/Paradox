#pragma once

#include "board.h"

// Core perft
u64 perft(Board& pos, int depth);
u64 perft_divide(Board& pos, int depth);

// Reference-based debugging
void perft_break(Board& pos, int depth);

// Perft suites
void run_perft_suite_fast();
void run_perft_suite_long();
void run_perft_suite_very_long();