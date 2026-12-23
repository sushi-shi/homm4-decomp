// The game's clock, in milliseconds.
#ifndef GAME_TIME_H
#define GAME_TIME_H

unsigned long get_time();
void          sleep_for(unsigned long milliseconds);

// The clock starts again at 0 after 49 days: compare two times only by their difference.
inline long elapsed_time(unsigned long time, unsigned long start)
{
	return time - start;
}

inline long elapsed_time(unsigned long start)
{
	return elapsed_time(get_time(), start);
}

#endif
