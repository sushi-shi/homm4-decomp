#include "precompiled.h"

#include "random.h"

#include <time.h>

static time_t g_start_time;

t_random_number_generator random(time(&g_start_time));
