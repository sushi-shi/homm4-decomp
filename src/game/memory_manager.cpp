#include "precompiled.h"

#include "memory_manager.h"

#include "platform/memory.h"

// The original gives the free memory of its own memory manager back to Windows here. The host's manager keeps its
// own house.
void discard_free_memory()
{
}

void set_fast_memory_debug()
{
}

unsigned long get_allocated_memory()
{
	return platform::allocated_memory();
}

unsigned long get_total_physical_memory()
{
	return platform::total_memory();
}
