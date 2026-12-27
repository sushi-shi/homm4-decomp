// The game's clock, in milliseconds.
#ifndef GAME_TIME_H
#define GAME_TIME_H

#include "fixed_ints.h"

u32           get_time();
void          sleep_for(u32 milliseconds);

// The clock starts again at 0 after 49 days: compare two times only by their difference.
inline i32 elapsed_time(u32 time, u32 start)
{
	return time - start;
}

inline i32 elapsed_time(u32 start)
{
	return elapsed_time(get_time(), start);
}

#endif
