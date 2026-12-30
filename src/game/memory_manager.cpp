#include "precompiled.h"

#include "memory_manager.h"

#include <smrtheap.h>
#include <windows.h>

#ifndef _DEBUG
i32 return_zero()
{
	return 0;
}

// Unused: nothing names these two.
static i32 (*g_unused_function)() = return_zero;
char g_unused_buffer[4104];

// Makes the default pool before anything else needs memory.
static i32 initialize_default_pool()
{
	if (MemDefaultPool == NULL)
		MemInitDefaultPool();
	return 0;
}

static i32 g_default_pool_initializer = initialize_default_pool();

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
	if (MemDefaultPool == NULL)
		MemInitDefaultPool();
	MemPoolShrink(MemDefaultPool);
}

void set_fast_memory_debug()
{
}

u32 get_allocated_memory()
{
	if (MemDefaultPool == NULL)
		MemInitDefaultPool();
	return MemPoolSize(MemDefaultPool);
}

u32 get_total_physical_memory()
{
	MEMORYSTATUS status;

	GlobalMemoryStatus(&status);
	return status.dwTotalPhys;
}
