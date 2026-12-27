#include "platform/memory.h"

#include "system.h"

u32 platform::total_memory()
{
	return 1u << 30;
}

u32 platform::allocated_memory()
{
	return system::allocated_memory();
}
