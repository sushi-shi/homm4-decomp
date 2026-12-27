// An idle processor that lives as long as somebody points to it.
#ifndef COUNTED_IDLE_PROCESSOR_H
#define COUNTED_IDLE_PROCESSOR_H

#include "fixed_ints.h"
#include "counted_object.h"
#include "idle_processor.h"

class t_counted_idle_processor : public t_counted_object, public t_idle_processor
{
public:
	t_counted_idle_processor(u32 delay)
		: t_idle_processor(0, delay)
	{
	}
};

#endif
