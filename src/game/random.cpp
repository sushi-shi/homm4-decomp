#include "precompiled.h"

#include "random.h"

#include "va.h"

#include <time.h>

DATA(0x00ac16fc)
static time_t g_start_time;

DATA(0x00ac16f8)
t_random_number_generator random(time(&g_start_time));
