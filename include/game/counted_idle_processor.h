// An idle processor that lives as long as somebody points to it.
//
// Evidence: the constructor of t_play_combat_animation (0x007dcc40) sets its tables, 0x00000000 and
// 0x00000008 of the object.
#ifndef COUNTED_IDLE_PROCESSOR_H
#define COUNTED_IDLE_PROCESSOR_H

#include "counted_object.h"
#include "idle_processor.h"

class t_counted_idle_processor : public t_counted_object, public t_idle_processor
{
public:
	t_counted_idle_processor(unsigned long delay)
		: t_idle_processor(0, delay)
	{
	}
	t_counted_idle_processor(unsigned long suspend_count, unsigned long delay)
		: t_idle_processor(suspend_count, delay)
	{
	}
};

#endif
