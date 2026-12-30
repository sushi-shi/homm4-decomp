#include "precompiled.h"

#include "random.h"

#include "platform/clock.h"

static time_t g_random_seed;

t_random_number_generator random(g_random_seed = platform::current_time());
