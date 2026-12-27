#include "precompiled.h"

#include "random.h"

#include "platform/clock.h"

static time_t g_start_time;

t_random_number_generator random(g_start_time = platform::current_time());
