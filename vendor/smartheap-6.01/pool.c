/* Pools: how they begin and end, and their settings. */
#include <string.h>

#include "shi.h"

/* A new pool begins with one page of the processor, but at least with this. */
#define FIRST_SIZE max(0x800, SMALLEST_PAGE)

DATA_AT(0x00ad310c)
t_pool* _shi_poolTerminating = 0;

VA(0x008dd250, 0x20)
t_pool* __stdcall MemPoolInit(unsigned int flags)
{
	return _shi_initPool(0x10, 0, 0, flags, 0, 0, 0, 0, 0);
}

/*
 * Dropped here: MemPoolInitFS, MemPoolInitRegion, MemPoolInitRegionEx, MemPoolInitNamedShared,
 * MemPoolInitNamedSharedEx, MemPoolAttachShared.
 */

/* Makes a pool that another process shares one of this task. */
VA(0x008dd270, 0x8e)
t_pool* shi_attachPool(t_pool* pool, char const* name)
{
	int known = 0;

	pool = _shi_registerShared(pool, name, 0, &known);
	if (pool && !known)
	{
		if (!TASK)
		{
			_shi_poolFree(pool, 0);
			pool = 0;
		}
		else
		{
			if (!LOCK_GLOBAL())
				return 0;
			*NEXT_POOL(pool) = TASK->pools;
			TASK->pools = pool;
			UNLOCK_GLOBAL();
		}
	}
	return pool;
}

VA(0x008dd300, 0x347)
t_pool* __fastcall _shi_initPool(unsigned short fixed_size, unsigned long count, unsigned long reserve, unsigned long flags,
	void* address, unsigned long processes, unsigned long* process_ids, SECURITY_ATTRIBUTES* security, char const* name)
{
	t_pool* pool;

	if (!TASK)
		return 0;
	if (!shi_enterPoolInitMutexReader())
		return 0;
	do
	{
		if (name)
		{
			pool = shi_attachPool(0, name);
			if (pool)
				goto done;
			pool = _shi_sysAllocNamedShared(FIRST_SIZE, reserve, flags | REGION_ONE_PAGE | 0x100, address, processes, process_ids,
				security, name);
		}
		else if (address)
			pool = shi_initPoolRegion(FIRST_SIZE, reserve, flags | REGION_ONE_PAGE | 0x100, address, security);
		else
			pool = _shi_sysAllocPool(0, FIRST_SIZE, flags & ~POOL_VIRTUAL_LOCK | REGION_ONE_PAGE | 0x100);
	}
	while (!pool && _shi_invokeErrorHandler1(0, ERROR_OUT_OF_MEMORY));
	if (!pool)
		goto done;

	memset(pool->pages, 0, sizeof pool->pages);
	pool->free_headers = 0;
	pool->unknown_20 = 0;
	pool->unknown_24 = 0;
	pool->magic = POOL_MAGIC;
	pool->flags = (unsigned short)(flags & ~POOL_LOCKED);
	pool->fixed_size = 0;
	pool->small_size = 0x100;
	pool->allocate_small = shi_allocSmallSize;
	if (!pool->page_size)
	{
		pool->page_size = LARGEST_PAGE;
		pool->quarter_page = LARGEST_PAGE >> 2;
	}
	pool->floor = 0;
	pool->ceiling = 0xfffffffe;
	pool->grow_increment = 0;
	pool->free_limit = 0x40000;
	pool->free_size = 0;
	pool->unknown_4c = 0;
	pool->unknown_50 = 0;
	pool->first_header.page = 0;
	pool->header_blocks = 0;
	if (flags & POOL_SHARED && !(flags & POOL_NAMED))
		flags |= POOL_LOCKED;
	if (flags & POOL_SERIALIZED)
		flags |= POOL_LOCKED;
	if (flags & POOL_LOCKED)
	{
		pool->lock_count = 0;
		pool->unknown_bc = 0;
		if (pool->flags & POOL_SHARED ? shi_initPoolMutexShr(pool, 0) : (InitializeCriticalSection(&pool->lock), 1))
			pool->flags = (unsigned short)flags;
		else
		{
			_shi_sysFreePool(pool, pool);
			pool = 0;
			goto done;
		}
	}
	if (flags & (POOL_SHARED | POOL_NAMED) && !_shi_registerShared(pool, name, 1, 0))
	{
		pool = 0;
		goto done;
	}
	if (!LOCK_GLOBAL())
		return 0;
	if (!(flags & POOL_SHARED))
		pool->owner.task = TASK;
	*NEXT_POOL(pool) = TASK->pools;
	TASK->pools = pool;
	UNLOCK_GLOBAL();
	pool->size = _shi_sysSize(pool);
	if (!MemPoolSetBlockSizeFS(pool, fixed_size))
	{
		_shi_poolFree(pool, 0);
		pool = 0;
	}
	else if (count)
		MemPoolPreAllocate(pool, count * pool->fixed_size, PAGE_FIXED_SIZE);
done:
	shi_leavePoolInitMutexReader();
	return pool;
}

VA(0x008dd650, 0xc6)
unsigned int __stdcall MemPoolSetPageSize(t_pool* pool, unsigned int size)
{
	unsigned short previous;

	CHECK_POOL(pool, 0);
	size = _shi_normalizePageSize(size);
	LOCK_POOL(pool, 0);
	if (size < pool->fixed_size + sizeof(t_page))
		previous = 0;
	else
	{
		previous = pool->page_size;
		pool->page_size = (unsigned short)size;
		pool->quarter_page = (unsigned short)size >> 2;
	}
	UNLOCK_POOL(pool);
	return previous;
}

/* Dropped here: _shi_getThreadPool. */

/* One, two, four... pages of the processor, but no more than fits in a segment. */
VA(0x008dd720, 0x71)
unsigned long __fastcall _shi_normalizePageSize(unsigned long size)
{
	unsigned long rounded;

	if (size == LARGEST_PAGE || size >= LARGEST_PAGE)
		return LARGEST_PAGE;
	if (size <= SMALLEST_PAGE)
		return SMALLEST_PAGE;
	for (rounded = SMALLEST_PAGE * 2; (unsigned short)rounded; rounded += rounded)
		if (size <= rounded)
			return rounded > LARGEST_PAGE ? LARGEST_PAGE : rounded;
	return LARGEST_PAGE;
}

VA(0x008dd7a0, 0xea)
int __stdcall MemPoolSetBlockSizeFS(t_pool* pool, unsigned short size)
{
	unsigned long rounded = size ? (unsigned short)((size + 3) & ~3) : 0;
	int done;

	CHECK_POOL(pool, 0);
	LOCK_POOL(pool, 0);
	if (rounded < size || rounded > (unsigned short)(pool->page_size - sizeof(t_page)) || rounded > 0xffff)
	{
		_shi_invokeErrorHandler1(pool, ERROR_BLOCK_TOO_BIG);
		done = 0;
	}
	else if (pool->pages[PAGE_FIXED_SIZE])
		done = 0;
	else
	{
		pool->fixed_size = (unsigned short)rounded;
		done = 1;
	}
	UNLOCK_POOL(pool);
	return done;
}

/*
 * Dropped: in the program only MemPoolSetSmallBlockAllocator names it, which is dropped too. The body is that of the DLL of 6.00.3,
 * which locks a pool as the program does; nothing in the program can be held against it.
 */
int __stdcall MemPoolSetSmallBlockSize(t_pool* pool, unsigned short size)
{
	int done;

	CHECK_POOL(pool, 0);
	LOCK_POOL(pool, 0);
	if (size > LARGEST_SMALL_BLOCK)
	{
		_shi_invokeErrorHandler1(pool, ERROR_BLOCK_TOO_BIG);
		done = 0;
	}
	else
	{
		pool->small_size = size;
		done = 1;
	}
	UNLOCK_POOL(pool);
	return done;
}

/* Dropped here: MemPoolSetFloor, MemPoolSetGrowIncrement, MemPoolSetFreeBytes, MemPoolSetCeiling, MemPoolFree. */

/* Frees a pool, and those that had to wait while another thread was busy. */
VA(0x008dd890, 0x1b0)
int __fastcall _shi_poolFree(t_pool* pool, int unknown)
{
	int clear = 1;
	int kind;
	t_page_header* header;
	void* block;
	void* next;

	switch (shi_enterPoolInitMutexWriter(pool))
	{
	case 0:
		return 0;
	case -1:
		return 1;
	}
	for (;;)
	{
		_shi_poolTerminating = pool;
		if (!LOCK_GLOBAL())
			return 0;
		if (pool->flags & (POOL_SHARED | POOL_NAMED))
		{
			clear = !_shi_unregisterShared(pool, 0);
			_shi_poolTerminating = 0;
			UNLOCK_GLOBAL();
		}
		else
		{
			_shi_taskRemovePool(pool);
			if (clear)
				pool->magic = 0;
			for (kind = 0; kind < PAGE_KINDS; kind++)
			{
				header = pool->pages[kind];
				if (header)
					do
					{
						if (clear)
							header->page->magic = 0;
						_shi_sysFree(header->page);
						header = header->next;
					}
					while (header != pool->pages[kind]);
			}
			for (block = pool->header_blocks; block; block = next)
			{
				next = *(void**)block;
				_shi_sysFree(block);
			}
			for (block = pool->unknown_24; block; block = next)
			{
				next = *(void**)block;
				_shi_sysFree(block);
			}
			if (pool->flags & POOL_LOCKED)
			{
				if (pool->flags & POOL_SHARED)
					shi_termPoolMutexShr(pool);
				else
					DeleteCriticalSection(&pool->lock);
			}
			_shi_poolTerminating = 0;
			UNLOCK_GLOBAL();
			_shi_sysFree(pool);
		}
		if (!shi_poolsToFree)
			break;
		if (!LOCK_GLOBAL())
			return 0;
		pool = shi_poolsToFree;
		shi_poolsToFree = pool->next_to_free;
		UNLOCK_GLOBAL();
	}
	shi_leavePoolInitMutexWriter();
	return 1;
}

/* Dropped here: MemPoolLock, MemPoolUnlock. */
