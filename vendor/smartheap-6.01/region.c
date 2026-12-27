/* Regions: the memory that SmartHeap has from Windows, cut into segments. */
#include <string.h>

#include "shi.h"

t_extent* __fastcall shi_addFreeSegment(t_pool* pool, t_segment* segment, unsigned long size);
t_extent* __fastcall shi_addExtent(t_pool* pool, t_segment* segment, unsigned long size, t_extent** ring,
	t_extent** unused);
void __fastcall shi_removeFreeSegment(t_pool* pool, t_extent* extent);
void __fastcall shi_removeExtent(t_pool* pool, t_extent* extent, t_extent** ring, t_extent** unused);
t_extent* shi_growRegion(t_pool* pool, void* address, t_extent* region, unsigned long size, unsigned long flags);
t_extent* __fastcall shi_addRegion(t_pool* pool, t_segment* segment, unsigned long size);
void shi_trimFreeSegments(t_pool* pool);
int shi_decommitSegment(t_pool* pool, t_segment* segment, unsigned long size, int count);
int shi_commitSegment(t_segment* segment, unsigned long from, unsigned long to, int count);
void shi_releaseSegment(t_pool* pool, t_extent* extent);
int shi_resizeRegion(t_pool* pool, void* address, unsigned long old_size, unsigned long* size, unsigned long flags);

/* The rings of the memory that is no pool's own. */
DATA_AT(0x00a89358)
static t_extent shi_freeEnd = {0, &shi_freeEnd, &shi_freeEnd, 0};

DATA_AT(0x00a89368)
static t_extent* shi_freeSegments = &shi_freeEnd;

DATA_AT(0x00a89370)
static t_extent shi_regionEnd = {0, &shi_regionEnd, &shi_regionEnd, 0};

DATA_AT(0x00a89380)
static t_extent* shi_regions = &shi_regionEnd;

/* How much a region grows by at least, how much free memory is kept, and from what size a block has a region of its own. */
DATA_AT(0x00a89384)
static unsigned long shi_growIncrement = 0x100000;

DATA_AT(0x00a89388)
static unsigned long shi_freeLimit = 0xa00000;

DATA_AT(0x00a8938c)
static unsigned long shi_largeBlock = 0x80000;

DATA_AT(0x00a89390)
static t_extent shi_noExtent = {0, 0, 0, 0xffffffff};

DATA_AT(0x00ad3114)
static t_extent* shi_unusedExtents;

DATA_AT(0x00ad3118)
static unsigned long shi_freeBytes;

DATA_AT(0x00ad311c)
unsigned long shi_systemPage = 0;

#define IS_USED(segment) ((segment)->is.size & SEGMENT_USED)
#define USED_SIZE(segment) ((segment)->is.size & ~SEGMENT_USED)
#define SEGMENT_SIZE(segment) (IS_USED(segment) ? USED_SIZE(segment) : (segment)->is.free->size)
#define FREE_EXTENT(segment) (IS_USED(segment) ? 0 : (segment)->is.free)
#define SEGMENT_AT(segment, distance) ((t_segment*)((char*)(segment) + (distance)))

/* The segment behind this one, if it is not the last. */
#define SEGMENT_AFTER(segment, size) ((segment)->region ? 0 : SEGMENT_AT(segment, size))

/* `to` is the last segment of the region now. */
#define MOVE_REGION(from, to) \
	{ \
		(to)->region = (from)->region; \
		(from)->region = 0; \
		(to)->region->segment = (to); \
	}

#define INIT_RING(ring, end) \
	(ring) = &(end); \
	(ring)->size = 0; \
	(ring)->segment = 0; \
	(ring)->next = (ring); \
	(ring)->previous = (ring)

/* The lists of a pool, or those outside of all pools. */
#define UNUSED_EXTENTS(pool) ((pool) ? &(pool)->unused_extents : &shi_unusedExtents)
#define FREE_SEGMENTS(pool) ((pool) ? &(pool)->free_segments : &shi_freeSegments)
#define REGIONS(pool) ((pool) ? &(pool)->regions : &shi_regions)

/* Only a shared pool has its memory in a region of its own. */
#define HAS_REGION(pool) ((pool)->flags & (POOL_SHARED | POOL_NAMED))

/*
 * Dropped here: MemProcessSetGrowIncrement, MemProcessSetFreeBytes, MemProcessSetLargeBlockThreshold, _shi_sysAlloc.
 */

VA(0x008ddfe0, 0x7a)
void* __fastcall _shi_sysAllocPool(t_pool* pool, unsigned long size, unsigned long flags)
{
	t_extent** ring;
	void* block;

	if (!LOCK_GLOBAL())
		return 0;
	if (flags & (POOL_SHARED | POOL_NAMED))
	{
		if (!pool)
		{
			UNLOCK_GLOBAL();
			_shi_invokeErrorHandler1(0, ERROR_BAD_FLAGS);
			return 0;
		}
		ring = &pool->free_segments;
	}
	else
	{
		pool = 0;
		ring = &shi_freeSegments;
	}
	block = _shi_sysAllocPool1(pool, ring, size, flags, 0);
	UNLOCK_GLOBAL();
	return block;
}

/* Finds a free segment, or lets a region grow, and cuts off what is too much. */
VA(0x008de060, 0x26e)
void* _shi_sysAllocPool1(t_pool* pool, t_extent** ring, unsigned long size, unsigned long flags, int in_place)
{
	t_segment* segment = 0;
	unsigned long length;

	size += SEGMENT_HEADER;
	if (flags & REGION_ONE_PAGE && size > LARGEST_PAGE)
		size = LARGEST_PAGE;
	size = ROUND_TO_PAGE(size);
	length = ROUND_TO_SEGMENT(size);
	if (size < shi_largeBlock || in_place || pool)
	{
		t_extent* at = *ring;
		t_extent* extent;
		t_segment* next;
		t_segment* rest;
		unsigned long kept;
		unsigned long committed;

		for (;;)
		{
			extent = &shi_noExtent;
			do
			{
				if (at->size >= size)
				{
					extent = at;
					break;
				}
				at = at->next;
			}
			while (at != *ring);
			if (!extent->segment)
			{
				extent = 0;
				break;
			}
			if (extent->segment->committed >= size
				|| shi_commitSegment(extent->segment, extent->segment->committed, size, 1))
				break;
			at = extent->next;
		}
		extent = extent ? extent : shi_growRegion(pool, 0, 0, size, flags & ~REGION_TOP_DOWN);
		if (extent)
		{
			/* Chosen for the match, not proven: a variable each for the segment and for the rest. */
			kept = extent->segment->committed;
			committed = extent->segment->committed;
			segment = extent->segment;
			segment->is.size = length | SEGMENT_USED;
			segment->committed = min(kept, ROUND_TO_SEGMENT(size));
			next = SEGMENT_AFTER(segment, extent->size);
			if (next)
				next->previous = extent->size - length;
			if (segment->committed > size)
			{
				int done = shi_decommitSegment(pool, segment, size, 1);

				if (!done)
					size = segment->committed;
			}
			rest = SEGMENT_AT(segment, length);
			if (extent->size > length && (committed > length || shi_commitSegment(rest, 0, SYSTEM_PAGE, 1)))
			{
				extent->segment = rest;
				extent->size -= length;
				if (segment->region)
					MOVE_REGION(segment, rest)
				else
					rest->region = 0;
				rest->is.free = extent;
				if (committed > length)
					rest->committed = committed - length;
				rest->previous = 0;
			}
			else
			{
				segment->is.free = 0;
				segment->is.size = extent->size | SEGMENT_USED;
				shi_removeFreeSegment(pool, extent);
			}
			shi_freeBytes -= segment->committed;
		}
	}
	if (!segment && !pool)
	{
		unsigned long got = size;

		segment = shi_commitOrReserve(0, 0, size, &got, flags | REGION_TOP_DOWN);
		if (segment)
		{
			segment->is.free = 0;
			segment->is.size = got | SEGMENT_USED;
			segment->region = 0;
			segment->committed = got;
			segment->previous = SEGMENT_ALONE;
		}
	}
	if (segment)
	{
		segment++;
		if (flags & REGION_ZERO)
			memset(segment, 0, size - SEGMENT_HEADER);
	}
	return segment;
}

VA(0x008de2d0, 0x9)
int __fastcall _shi_sysFree(void* block)
{
	return _shi_sysFreePool(0, block);
}

/* Joins the segment with the free ones before and behind it. */
VA(0x008de2e0, 0x267)
int __fastcall _shi_sysFreePool(t_pool* pool, void* block)
{
	unsigned long size;
	int done = 1;
	t_segment* segment = (t_segment*)block - 1;
	unsigned long joined = 0;
	t_extent* extent = 0;

	if (pool && !HAS_REGION(pool))
		pool = 0;
	if (!LOCK_GLOBAL())
		return 0;
	if (segment->previous == SEGMENT_ALONE)
		done = shi_decommitAndRelease(pool, segment, USED_SIZE(segment), REGION_TOP_DOWN, 0);
	else
	{
		unsigned long committed;
		t_segment* next;

		size = USED_SIZE(segment);
		shi_freeBytes += committed = segment->committed;
		next = SEGMENT_AFTER(segment, size);
		if (segment->previous)
		{
			t_segment* before = (t_segment*)((char*)segment - segment->previous);

			extent = FREE_EXTENT(before);
			committed += before->committed;
			if (before->committed < extent->size)
				joined = extent->size + size;
			else
				before->committed += segment->committed;
			extent->size += size;
			size = extent->size;
			if (segment->region)
				MOVE_REGION(segment, extent->segment)
			segment = extent->segment;
		}
		if (next)
		{
			if (!IS_USED(next))
			{
				if (joined)
					joined += next->committed;
				else if (committed < size)
					joined = size + next->committed;
				else
					segment->committed += next->committed;
				committed += next->committed;
				if (extent)
				{
					extent->size += FREE_EXTENT(next)->size;
					shi_removeFreeSegment(pool, FREE_EXTENT(next));
				}
				else
				{
					extent = FREE_EXTENT(next);
					extent->segment = segment;
					extent->size += size;
				}
				size = extent->size;
				if (next->region)
					MOVE_REGION(next, segment)
				next = SEGMENT_AFTER(segment, size);
			}
			if (next)
				next->previous = size;
		}
		if (!extent)
			extent = shi_addFreeSegment(pool, segment, size);
		segment->is.free = extent;
		if (joined)
		{
			extent->segment->committed = joined;
			if (shi_decommitSegment(pool, extent->segment, SYSTEM_PAGE, 0))
				shi_freeBytes += SYSTEM_PAGE - committed;
		}
		if (shi_freeBytes > shi_freeLimit)
			shi_trimFreeSegments(pool);
	}
	UNLOCK_GLOBAL();
	return done;
}

VA(0x008de550, 0x7d)
void* __fastcall _shi_sysReallocPool(t_pool* pool, void* block, unsigned long size, unsigned long flags)
{
	void* moved;

	if (pool && !HAS_REGION(pool))
		pool = 0;
	if (_shi_sysResizePool(pool, block, size, flags))
		return block;
	moved = _shi_sysAllocPool(pool, size, flags);
	if (moved)
	{
		unsigned long old_size = _shi_sysSize(block);

		memcpy(moved, block, min(size, old_size));
		_shi_sysFreePool(pool, block);
	}
	return moved;
}

/* Dropped here: _shi_sysResize. */

/* Changes the size of a block where it is. */
VA(0x008de5d0, 0x304)
int __fastcall _shi_sysResizePool(t_pool* pool, void* block, unsigned long size, unsigned long flags)
{
	t_segment* segment = (t_segment*)block - 1;
	unsigned long committed = segment->committed;
	unsigned long total = USED_SIZE(segment);
	unsigned long wanted = size;
	unsigned long length;
	int done = 0;

	if (pool && !HAS_REGION(pool))
		pool = 0;
	size += SEGMENT_HEADER;
	if (flags & REGION_ONE_PAGE && size > LARGEST_PAGE)
		size = LARGEST_PAGE;
	size = ROUND_TO_PAGE(size);
	length = ROUND_TO_SEGMENT(size);
	if (!LOCK_GLOBAL())
		return 0;
	if (segment->previous == SEGMENT_ALONE)
	{
		done = shi_resizeRegion(pool, segment, committed, &size, flags | REGION_TOP_DOWN);
		if (done)
		{
			segment->committed = size;
			segment->is.size = size | SEGMENT_USED;
			size -= SEGMENT_HEADER;
			if (flags & REGION_ZERO && size > wanted)
				memset((char*)block + wanted, 0, size - wanted);
		}
	}
	else if (size <= committed)
	{
		if (length < total)
		{
			t_segment* rest;

			segment->is.size = length | SEGMENT_USED;
			rest = SEGMENT_AT(segment, length);
			if (segment->region)
				MOVE_REGION(segment, rest)
			else
				rest->region = 0;
			rest->is.size = (total - length) | SEGMENT_USED;
			rest->previous = 0;
			rest->committed = committed - length;
			_shi_sysFreePool(pool, rest + 1);
			committed = length;
			segment->committed = length;
		}
		if (size < committed && !shi_decommitSegment(pool, segment, size, 0))
			size = segment->committed;
		size -= SEGMENT_HEADER;
		if (flags & REGION_ZERO && size > wanted)
			memset((char*)block + wanted, 0, size - wanted);
		done = 1;
	}
	else
	{
		if (committed < total)
			shi_commitSegment(segment, segment->committed, min(size, total), 0);
		if (segment->committed < size)
		{
			if (segment->committed == total)
			{
				t_segment* resized = segment;
				t_extent** region = &segment->region;
				t_extent* extent;

				segment = SEGMENT_AFTER(segment, total);
				if (segment)
					extent = FREE_EXTENT(segment);
				else
					extent = shi_growRegion(pool, SEGMENT_AT(resized, total), *region, size - total, 0);
				if (extent && extent->size >= length - total)
				{
					t_segment* more = _shi_sysAllocPool1(pool, &extent, size - total - SEGMENT_HEADER, flags, 1);

					if (more)
					{
						more--;
						resized->is.size += USED_SIZE(more);
						resized->committed += more->committed;
						if (more->region)
						{
							*region = more->region;
							more->region = 0;
							(*region)->segment = resized;
						}
						if (flags & REGION_ZERO)
							memset(more, 0, sizeof *more);
						done = 1;
					}
				}
			}
		}
		else
			done = 1;
	}
	UNLOCK_GLOBAL();
	return done;
}

VA(0x008de8e0, 0x7)
unsigned long __fastcall _shi_sysSize(void* block)
{
	return ((t_segment*)block - 1)->committed - SEGMENT_HEADER;
}

VA(0x008de8f0, 0x29)
t_extent* __fastcall shi_addFreeSegment(t_pool* pool, t_segment* segment, unsigned long size)
{
	return shi_addExtent(pool, segment, size, FREE_SEGMENTS(pool), UNUSED_EXTENTS(pool));
}

/* Without a ring it only sees to it that there is an unused extent. */
VA(0x008de920, 0xd2)
t_extent* __fastcall shi_addExtent(t_pool* pool, t_segment* segment, unsigned long size, t_extent** ring,
	t_extent** unused)
{
	t_extent* extent = *unused;
	t_extent* at;

	if (extent)
	{
		if (!ring)
			return extent;
		*unused = extent->next;
	}
	else
	{
		unsigned long bytes = SYSTEM_PAGE;
		t_extent* last;
		t_extent* next;

		extent = shi_commitOrReserve(pool, 0, bytes, &bytes, 0);
		if (!extent)
		{
			_shi_invokeErrorHandler1(0, ERROR_OUT_OF_MEMORY);
			return 0;
		}
		bytes &= ~(sizeof(t_extent) - 1);
		extent = (t_extent*)(((unsigned long)extent + sizeof(t_extent) - 1) & ~(sizeof(t_extent) - 1));
		at = extent;
		last = (t_extent*)((char*)extent + bytes) - 1;
		if (ring)
			at++;
		next = 0;
		do
		{
			at->next = next;
			next = at;
		}
		while (at++ < last);
		*unused = next;
	}
	if (ring)
	{
		at = (*ring)->previous;
		extent->size = size;
		extent->segment = segment;
		while (at->segment > segment)
			at = at->previous;
		extent->previous = at;
		extent->next = at->next;
		at->next->previous = extent;
		at->next = extent;
	}
	return extent;
}

VA(0x008dea00, 0x22)
void __fastcall shi_removeFreeSegment(t_pool* pool, t_extent* extent)
{
	shi_removeExtent(pool, extent, FREE_SEGMENTS(pool), UNUSED_EXTENTS(pool));
}

VA(0x008dea30, 0x20)
void __fastcall shi_removeExtent(t_pool* pool, t_extent* extent, t_extent** ring, t_extent** unused)
{
	extent->previous->next = extent->next;
	extent->next->previous = extent->previous;
	extent->next = *unused;
	*unused = extent;
}

/* The first segment of a pool with a region of its own. */
VA(0x008dea50, 0x82)
void shi_initRegion(void* address, unsigned long reserved, unsigned long committed)
{
	t_segment* segment = address;
	t_pool* pool = (t_pool*)(segment + 1);

	segment->is.size = committed | SEGMENT_USED;
	segment->region = 0;
	segment->committed = committed;
	segment->previous = 0;
	pool->base = address;
	pool->reserved = reserved - SEGMENT_HEADER;
	pool->committed = committed - SEGMENT_HEADER;
	pool->unused_extents = 0;
	pool->free_segments = &pool->free_end;
	pool->free_end.segment = 0;
	pool->free_end.next = pool->free_end.previous = &pool->free_end;
	pool->free_end.size = 0;
	INIT_RING(pool->regions, pool->region_end);
}

/*
 * More memory from Windows: at `address`, else behind one of the regions, else anywhere. Gives the free segment that the new
 * memory belongs to.
 */
VA(0x008deae0, 0x20a)
t_extent* shi_growRegion(t_pool* pool, void* address, t_extent* region, unsigned long size, unsigned long flags)
{
	unsigned long got;
	t_extent** ring;
	t_extent** unused;
	t_segment* segment;
	char* block;
	t_extent* extent;

	size = ROUND_TO_SEGMENT(size);
	if (pool)
	{
		ring = &pool->regions;
		unused = &pool->unused_extents;
	}
	else
	{
		ring = &shi_regions;
		unused = &shi_unusedExtents;
	}
	if (address || shi_addExtent(pool, 0, size, 0, unused))
	{
		if (!region)
			region = (*ring)->next;
		if (region == *ring)
			region = 0;
		do
		{
			if (address)
				segment = address;
			else if (region)
				segment = SEGMENT_AT(region->segment, SEGMENT_SIZE(region->segment));
			else
				segment = 0;
			if (address)
				got = size;
			else
				got = max(ROUND_TO_SEGMENT(size), shi_growIncrement);
			block = shi_commitOrReserve(pool, segment, size, &got, flags);
			if (!block)
			{
				if (address)
					break;
				if (region)
				{
					region = region->next;
					if (region == *ring)
						region = 0;
				}
			}
		}
		while (!block && segment);
		if (block)
		{
			segment = (t_segment*)ROUND_TO_SEGMENT((unsigned long)block);
			size = got & SEGMENT_MASK;
			if (region)
			{
				if (!IS_USED(region->segment))
				{
					t_segment* last = region->segment;

					extent = FREE_EXTENT(last);
					if (last->committed < extent->size && !shi_commitSegment(last, last->committed, extent->size, 1))
						last = 0;
					if (last == region->segment)
					{
						segment = last;
						extent->size += size;
						last->committed += size;
					}
				}
				if (segment != region->segment)
				{
					extent = shi_addFreeSegment(pool, segment, size);
					segment->is.free = extent;
					segment->previous = 0;
					segment->committed = extent->size;
					MOVE_REGION(region->segment, segment)
				}
				region->size += size;
			}
			else
			{
				region = shi_addFreeSegment(pool, segment, size);
				segment->is.free = region;
				segment->region = shi_addRegion(pool, segment, size);
				segment->committed = region->size;
				segment->previous = 0;
			}
			shi_freeBytes += size;
			return FREE_EXTENT(segment);
		}
	}
	return 0;
}

VA(0x008decf0, 0x2c)
t_extent* __fastcall shi_addRegion(t_pool* pool, t_segment* segment, unsigned long size)
{
	return shi_addExtent(pool, segment, size, REGIONS(pool), UNUSED_EXTENTS(pool));
}

/* Gives memory of free segments back until no more than the limit is left. */
VA(0x008ded20, 0xdf)
void shi_trimFreeSegments(t_pool* pool)
{
	t_extent* first = pool ? pool->free_segments : shi_freeSegments;
	t_extent* extent = first;
	t_extent* previous;

	if (!pool)
	{
		t_extent* region = shi_regions->previous;

		do
		{
			previous = region->previous;
			if (region->segment && !IS_USED(region->segment))
				shi_decommitSegment(0, region->segment, SYSTEM_PAGE, 1);
			region = previous;
		}
		while (region != shi_regions && shi_freeBytes > shi_freeLimit);
	}
	do
	{
		previous = extent->previous;
		if (extent->segment && extent->segment->committed > SYSTEM_PAGE)
			shi_decommitSegment(pool, extent->segment, SYSTEM_PAGE, 1);
		if (shi_freeBytes <= shi_freeLimit)
			break;
		extent = previous;
	}
	while (extent != first);
}

/* Keeps `size` bytes of a segment. A free one at the end of its region is given back wholly. */
VA(0x008dee00, 0x7e)
int shi_decommitSegment(t_pool* pool, t_segment* segment, unsigned long size, int count)
{
	if (segment->committed > SYSTEM_PAGE && !shi_decommit((char*)segment + size, segment->committed - size))
		return 0;
	if (count)
		shi_freeBytes += size - segment->committed;
	segment->committed = size;
	if (segment->region && !IS_USED(segment))
		shi_releaseSegment(pool, segment->is.free);
	return 1;
}

VA(0x008dee80, 0x43)
int shi_commitSegment(t_segment* segment, unsigned long from, unsigned long to, int count)
{
	unsigned long more = to - from;

	if (shi_commit((char*)segment + from, more))
	{
		if (count)
			shi_freeBytes += more;
		segment->committed = to;
		return 1;
	}
	return 0;
}

VA(0x008deed0, 0x7d)
void shi_releaseSegment(t_pool* pool, t_extent* extent)
{
	unsigned long released = 0;

	if (!pool)
	{
		shi_release((char*)extent->segment + SYSTEM_PAGE, extent->size - SYSTEM_PAGE, 1, &released);
		if (released == extent->size)
			shi_removeFreeSegment(0, extent);
		else
		{
			extent->size -= released;
			extent->segment->region->size -= released;
		}
	}
}

VA(0x008def50, 0x7b)
int shi_resizeRegion(t_pool* pool, void* address, unsigned long old_size, unsigned long* size, unsigned long flags)
{
	if (*size <= old_size)
	{
		if (*size >= old_size || shi_decommitAndRelease(pool, (char*)address + *size, old_size - *size, flags, 1))
			return 1;
	}
	else
	{
		unsigned long more = *size - old_size;

		if (shi_commitOrReserve(pool, (char*)address + old_size, more, &more, flags))
		{
			*size = old_size + more;
			return 1;
		}
	}
	return 0;
}

/* Makes a region for a pool at an address that the caller chose. */
VA(0x008defd0, 0x1c8)
t_pool* __fastcall shi_initPoolRegion(unsigned long size, unsigned long reserve, unsigned long flags, void* address,
	SECURITY_ATTRIBUTES* security)
{
	t_segment* segment;
	unsigned long offset;
	unsigned long rest;

	if (flags & REGION_IN_POOL)
		return _shi_sysAllocPool(address, size, flags);
	size += SEGMENT_HEADER;
	if (flags & REGION_ONE_PAGE && size > LARGEST_PAGE)
		size = LARGEST_PAGE;
	if ((unsigned long)address & (SYSTEM_PAGE - 1))
	{
		if (reserve < SEGMENT_BYTES)
			return 0;
		reserve -= SYSTEM_PAGE - ((unsigned long)address & (SYSTEM_PAGE - 1));
		address = (void*)ROUND_TO_PAGE((unsigned long)address);
	}
	offset = (unsigned long)address & (SEGMENT_BYTES - 1);
	if (offset && size <= SEGMENT_BYTES - offset)
		size = SEGMENT_BYTES - offset;
	else
		size = ROUND_TO_SEGMENT(size);
	if (reserve < size + SEGMENT_BYTES)
		return 0;
	reserve = (reserve - size) & SEGMENT_MASK;
	rest = reserve;
	reserve += size;
	if (reserve < rest)
		return 0;
	segment = address;
	if (!(flags & POOL_REGION))
	{
		if (!LOCK_GLOBAL())
			return 0;
		segment = shi_commitOrReserve(address, address, size, &size, 0);
		UNLOCK_GLOBAL();
		if (!segment)
			return 0;
	}
	if (flags & REGION_ZERO)
		memset(segment, 0, size);
	shi_initRegion(segment, reserve, size);
	if (flags & POOL_SHARED && !shi_registerRegion((t_pool*)(segment + 1), flags, security))
		return 0;
	return (t_pool*)(segment + 1);
}
