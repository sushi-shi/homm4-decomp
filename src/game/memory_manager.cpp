#include "precompiled.h"

#include "memory_manager.h"

#include <smrtheap.h>
#include <windows.h>

#ifndef _DEBUG
// Only g_unused_function points to it.
int return_zero()
{
	return 0;
}

// Unused: nothing names these two.
static int (*g_unused_function)() = return_zero;
char g_unused_buffer[4104];

// Makes the default pool before anything else needs memory.
static int initialize_default_pool()
{
	if (MemDefaultPool == 0)
		MemInitDefaultPool();
	return 0;
}

static int g_default_pool_initializer = initialize_default_pool();

// Only does something in the version of the library that looks for errors.
class t_default_pool_closer
{
public:
	~t_default_pool_closer()
	{
	}
};

static t_default_pool_closer g_default_pool_closer;
#endif

void discard_free_memory()
{
	if (MemDefaultPool == 0)
		MemInitDefaultPool();
	MemPoolShrink(MemDefaultPool);
}

void set_fast_memory_debug()
{
}

unsigned long get_allocated_memory()
{
	if (MemDefaultPool == 0)
		MemInitDefaultPool();
	return MemPoolSize(MemDefaultPool);
}

unsigned long get_total_physical_memory()
{
	MEMORYSTATUS status;

	GlobalMemoryStatus(&status);
	return status.dwTotalPhys;
}
