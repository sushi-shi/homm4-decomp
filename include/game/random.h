// The random numbers of the game.
#ifndef RANDOM_H
#define RANDOM_H

#include <stdlib.h>

#include "random_number_generator.h"

// The C library of Linux and of the browser has a function random() in <stdlib.h>. The game's generator keeps its
// name in the source and has this one in the program.
#define random heroes4_random

extern t_random_number_generator random;

#endif
