/* The heap of the C library: `malloc` and its family, from the default pool. */
#include "va.h"

#include <malloc.h>

#include "shi.h"

/* The size that a request takes: whole units of four bytes, and never none. */
#define BLOCK_SIZE(size) ((size) == 0 ? 4 : ((size) + 3) & ~3)

VA(0x008dbc50, 0x7a)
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

VA(0x008dbcd0, 0x6e)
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

VA(0x008dbd40, 0x4a)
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

VA(0x008dbd90, 0xf)
void __cdecl free(void* block)
{
	if (block)
		MemFreePtr(block);
}

VA(0x008dbda0, 0x2a)
void* __cdecl _expand(void* block, size_t size)
{
	return MemReAllocPtr(block, BLOCK_SIZE(size), BLOCK_IN_PLACE) ? block : 0;
}

VA(0x008dbdd0, 0x4)
int __cdecl _heapadd(void* memory, size_t size)
{
	return -1;
}

VA(0x008dbde0, 0x8c)
int __cdecl _heapwalk(_HEAPINFO* info)
{
	DATA_AT(0x00ad30a8)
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

VA(0x008dbe70, 0x25)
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

VA(0x008dbea0, 0x12)
int __cdecl _heapmin(void)
{
	if (MemDefaultPool)
		MemPoolShrink(MemDefaultPool);
	return 0;
}

VA(0x008dbec0, 0xd)
size_t __cdecl _msize(void* block)
{
	return MemSizePtr(block) & ~3;
}

VA(0x008dbed0, 0x1e)
int __cdecl _heapchk(void)
{
	if (!MemDefaultPool)
		return -1;
	return MemPoolCheck(MemDefaultPool) ? _HEAPOK : _HEAPBADNODE;
}

VA(0x008dbef0, 0x5)
int __cdecl _heapset(unsigned int fill)
{
	return _heapchk();
}
