#include "precompiled.h"

#include "memory_manager.h"

#include "va.h"

#include <smrtheap.h>
#include <windows.h>

#ifndef _DEBUG
// Makes the default pool before anything else needs memory.
static int initialize_default_pool()
{
	if (MemDefaultPool == 0)
		MemInitDefaultPool();
	return 0;
}

DATA(0x00abe874)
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

VA(0x007946c0, 0x1a)
void discard_free_memory()
{
	if (MemDefaultPool == 0)
		MemInitDefaultPool();
	MemPoolShrink(MemDefaultPool);
}

// Folded with t_abstract_combat_object::on_moving. In the debug build of 2002 it was empty as well.
void set_fast_memory_debug()
{
}

VA(0x007946e0, 0x1a)
unsigned long get_allocated_memory()
{
	if (MemDefaultPool == 0)
		MemInitDefaultPool();
	return MemPoolSize(MemDefaultPool);
}

VA(0x00794700, 0x16)
unsigned long get_total_physical_memory()
{
	MEMORYSTATUS status;

	GlobalMemoryStatus(&status);
	return status.dwTotalPhys;
}
