#pragma once

#include "board.h"

#include <string>

bool        gives_check(Board& pos, Move m);
std::string move_to_san(Board& pos, Move m);