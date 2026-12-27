/* The heap of the C library: `malloc` and its family, from the default pool. */
#include <malloc.h>

#include "shi.h"

/* The size that a request takes: whole units of four bytes, and never none. */
#define BLOCK_SIZE(size) ((size) == 0 ? 4 : ((size) + 3) & ~3)

void* __cdecl malloc(size_t size)
{
	void* block;
	unsigned int flags = 0;

	if (!MemDefaultPool && !MemInitDefaultPool())
		return 0;
	if (MemDefaultPoolFlags & POOL_ZERO)
		flags = BLOCK_ZERO;
	size = BLOCK_SIZE(size);
	while (!(block = MemAllocPtr(MemDefaultPool, size, flags)) && shi_call_new_handler_msc(size, 1))
		;
	return block;
}

void* __cdecl calloc(size_t count, size_t size)
{
	void* block;

	size *= count;
	if (!MemDefaultPool && !MemInitDefaultPool())
		return 0;
	size = BLOCK_SIZE(size);
	while (!(block = MemAllocPtr(MemDefaultPool, size, BLOCK_ZERO)) && shi_call_new_handler_msc(size, 1))
		;
	return block;
}

void* __cdecl realloc(void* block, size_t size)
{
	unsigned int flags;

	if (!block)
		return malloc(size);
	if (!size)
	{
		free(block);
		return 0;
	}
	flags = 0;
	if (MemDefaultPoolFlags & POOL_ZERO)
		flags = BLOCK_ZERO;
	size = BLOCK_SIZE(size);
	return MemReAllocPtr(block, size, flags);
}

void __cdecl free(void* block)
{
	if (block)
		MemFreePtr(block);
}

void* __cdecl _expand(void* block, size_t size)
{
	return MemReAllocPtr(block, BLOCK_SIZE(size), BLOCK_IN_PLACE) ? block : 0;
}

int __cdecl _heapadd(void* memory, size_t size)
{
	return -1;
}

int __cdecl _heapwalk(_HEAPINFO* info)
{
	static t_pool_entry entry;

	if (!MemDefaultPool)
		return -1;
	if (!info || (info->_pentry && !MemCheckPtr(MemDefaultPool, info->_pentry)))
		return _HEAPBADPTR;
	if (!info->_pentry)
		entry.entry = 0;
	switch (MemPoolWalk(MemDefaultPool, &entry))
	{
	case 1:
		info->_pentry = entry.entry;
		info->_size = entry.size;
		info->_useflag = entry.in_use ? _USEDENTRY : _FREEENTRY;
		return _HEAPOK;
	case 0:
		return _HEAPEND;
	default:
		return _HEAPBADNODE;
	}
}

size_t __cdecl _heapused(size_t* used, size_t* committed)
{
	size_t size;

	if (!MemDefaultPool)
		return 0;
	size = MemPoolSize(MemDefaultPool);
	if (used)
		*used = size;
	if (committed)
		*committed = size;
	return size;
}

int __cdecl _heapmin(void)
{
	if (MemDefaultPool)
		MemPoolShrink(MemDefaultPool);
	return 0;
}

size_t __cdecl _msize(void* block)
{
	return MemSizePtr(block) & ~3;
}

int __cdecl _heapchk(void)
{
	if (!MemDefaultPool)
		return -1;
	return MemPoolCheck(MemDefaultPool) ? _HEAPOK : _HEAPBADNODE;
}

int __cdecl _heapset(unsigned int fill)
{
	return _heapchk();
}
