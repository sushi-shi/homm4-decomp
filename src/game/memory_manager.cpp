#include "precompiled.h"

#include "memory_manager.h"

#include "va.h"

#include <smrtheap.h>
#include <windows.h>

#ifndef _DEBUG
// Evidence: folded with t_abstract_combat_object::get_compound_object. LINK merges a
// static function only with another static one, so this one is not static. Only
// g_unused_function points to it.
int return_zero()
{
	return 0;
}

// Dead in retail (never used): nothing names these two. What they were for is not known, and the
// names and types are ours.
//
// Evidence: only their place says that they belong to this file. .data has one pointer between
// the data of memory_buffer and memory_window, to a function that is only `return 0`. .bss has
// 4,104 bytes behind g_default_pool_initializer, and VC6 lays the variables of .bss in the
// reverse order of their declarations. It drops a static that nothing uses, so the buffer is not
// static here. A static buffer would stay as well if a function used it that the linker left out.
// Version 2.2 has both, with the same size, and the initializer of the pool; the versions before
// have none of the three, nor has the debug build.
DATA(0x00a73248)
static int (*g_unused_function)() = return_zero;
DATA(0x00abe878)
char g_unused_buffer[4104];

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

// Evidence: folded with t_abstract_combat_object::on_moving. In the debug build
// it was empty as well.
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
