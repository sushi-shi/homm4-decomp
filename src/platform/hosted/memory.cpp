#include "platform/memory.h"

#include "system.h"

unsigned long platform::total_memory()
{
	return 1ul << 30;
}

unsigned long platform::allocated_memory()
{
	return system::allocated_memory();
}
