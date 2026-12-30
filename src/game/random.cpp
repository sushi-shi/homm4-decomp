#include "precompiled.h"

#include "random.h"

#include <time.h>

static time_t g_random_seed;

t_random_number_generator random(time(&g_random_seed));
