// An idle processor that lives as long as somebody points to it.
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
};

#endif
