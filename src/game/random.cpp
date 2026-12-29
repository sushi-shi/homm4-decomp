#include "precompiled.h"

#include "random.h"

#include <time.h>

DATA_AT(0x00ac16fc)
static time_t g_random_seed;

DATA_AT(0x00ac16f8)
t_random_number_generator random(time(&g_random_seed));
