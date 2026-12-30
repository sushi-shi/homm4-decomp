/* The blocks of a pool: taken from its pages, given back, and changed in size. */
#include "shi.h"

/* The shortest block of any size, with the word in front of it. */
#define SHORTEST_BLOCK 12

/* The page headers that fit in a block of them, and in the segment of the pool behind the first. */
#define HEADERS_IN_BLOCK(length) (((length) - SEGMENT_HEADER - sizeof(void*)) / sizeof(t_page_header))
#define HEADERS_IN_POOL(length) (((length) - sizeof(t_pool)) / sizeof(t_page_header))

/* The length of a block of any size without the bits. */
/* A page stands behind the header of its segment. */
typedef struct { char header[SEGMENT_HEADER]; t_page page; } t_page_segment;
#define SEGMENT_OF(block) ((t_page_segment*)((unsigned long)(block) & SEGMENT_MASK))

/* The least that may be left of a block as a free one: the page's own least where the block is fixed. */
#define SHORTEST_FREE(block, page) ((block)->word & VARIABLE_MOVEABLE ? SHORTEST_BLOCK : *(unsigned short*)&(page)->unused)

#define LENGTH(block) ((unsigned short)((block)->word & 0xfffc))
#define USED_LENGTH(block) ((unsigned short)((block)->word & 0x7ffc))
#define BLOCK_AT(block, distance) ((t_variable*)((char*)(block) + (distance)))

/* A free block has its length at its end, too. */
#define LENGTH_BEFORE(block) (((unsigned short*)(block))[-1])

#define UNLINK(block) \
	{ \
		(block)->previous->next = (block)->next; \
		(block)->next->previous = (block)->previous; \
	}

/* Puts a free block behind the block that stands for the end of the page. */
#define LINK(block, last) \
	{ \
		(block)->previous = (last); \
		(block)->next = (last)->next; \
		(last)->next->previous = (block); \
		(last)->next = (block); \
	}

/* Adds something to a ring, which may be empty. */
#define ADD_TO_RING(added, first) \
	if (!(first)) \
		(added)->next = (added)->previous = (added); \
	else \
		LINK(added, first)

/* Set by the file of the moveable blocks, which the program does not have. */
typedef unsigned short (__fastcall* t_compact_pool)(t_pool* pool, unsigned short length);
typedef unsigned short (__fastcall* t_compact_page)(t_page* page, unsigned short length, int unknown);

DATA_AT(0x00ad309c)
t_compact_pool _shi_compactPoolFn = 0;

DATA_AT(0x00ad30a0)
t_compact_page _shi_compactPageFn = 0;

/* MemPoolSetHighThreads sets this one, which the program does not have. */
DATA_AT(0x00a88fc0)
int shi_highThreads = 1;

unsigned long shi_addPages(t_pool* pool, unsigned short kind, unsigned long size);
int __fastcall _shi_initPageHeaders(t_pool* pool);
t_page_header* __fastcall shi_allocPageHeader(t_pool* pool);
void __fastcall shi_freePageHeader(t_pool* pool, t_page_header* header);
t_page* __fastcall _shi_newPage(t_pool* pool, unsigned short kind, unsigned long size, unsigned int flags,
	unsigned long small_size);
int __fastcall _shi_deletePage(t_page* page, int always);
unsigned short __fastcall _shi_initPageExternal(t_page* page, unsigned int flags);
void* __fastcall _shi_allocExternal(t_pool* pool, unsigned int flags, unsigned long size);
void __fastcall _shi_freeExternal(void* block, int* page_freed);
unsigned short __fastcall _shi_initPageFS(t_pool* pool, t_page* page, unsigned long length);
void __fastcall _shi_initLinksFS(t_page* page, unsigned short size, unsigned long length);
void* __fastcall _shi_allocFS(t_pool* pool);
void __fastcall _shi_freeFS(void* block, int* page_freed);
unsigned short __fastcall _shi_initPageVariable(t_page* page, unsigned short length);
unsigned short __fastcall shi_initPageSmall(t_page* page, unsigned long length);
unsigned short __fastcall shi_initPageSmallSize(t_page* page, unsigned long length, unsigned long size);
void* __fastcall shi_allocSmall(t_pool* pool, unsigned int flags, unsigned long size);
void __fastcall shi_freeSmall(void* block, int* page_freed);
static void __fastcall shi_freeNothing(void* block, int* page_freed);
void __fastcall shi_freeSmallSize(void* block, int* page_freed);
void* __fastcall _shi_allocVar(t_pool* pool, unsigned int flags, unsigned long size);
void* __fastcall _shi_allocBlock(t_page* page, unsigned short length, unsigned int flags);
void __fastcall _shi_freeVar(void* block, int* page_freed);
unsigned short __fastcall _shi_resizeAny(void** moved, void* block, unsigned long size, unsigned int flags);
int __fastcall _shi_resizeExternal(t_page* page, void** moved, unsigned long size, unsigned int flags);
int __fastcall _shi_resizeVar(t_variable* block, unsigned short size);

typedef void (__fastcall* t_free)(void* block, int* page_freed);

/* By the kind of the page. */
DATA_AT(0x00a88fc8)
t_free _shi_freeFns[PAGE_KINDS] = {
	_shi_freeVar,
	_shi_freeFS,
	_shi_freeVar,
	_shi_freeExternal,
	shi_freeNothing,
	shi_freeSmallSize,
	shi_freeNothing,
};

#ifndef SHI_MFC
/* Nothing refers to it. The campaign editor's library does not have it (0x00816e1c), and the DLL of 6.01.3 neither. */
DATA_AT(0x00a88fe4)
int shi_heapUnused = 1;
#endif

/* Gives the pages without blocks back to Windows. */
VA(0x008d9930, 0x98)
unsigned long __stdcall MemPoolShrink(t_pool* pool)
{
	unsigned long freed;

	CHECK_POOL(pool, -1);
	LOCK_POOL(pool, -1);
	freed = _shi_shrinkPool(pool);
	UNLOCK_POOL(pool);
	return freed;
}

VA(0x008d99d0, 0xa5)
unsigned long __fastcall _shi_shrinkPool(t_pool* pool)
{
	unsigned long before = pool->size;
	unsigned short kind;
	t_page_header* header;
	t_page_header* next;
	t_page_header* kept;

	for (kind = 0; kind < PAGE_KINDS; kind++)
	{
		if ((header = pool->pages[kind]) && kind != PAGE_EXTERNAL && kind != PAGE_SMALL)
		{
			kept = 0;
			do
			{
				t_page* page = header->page;

				next = header->next;
				if (!page->used)
				{
					if (!_shi_deletePage(page, 1))
						goto done;
					if (header == next)
						next = 0;
				}
				else if (!kept)
					kept = header;
				header = next;
			}
			while (header != kept);
		}
	}
	if (_shi_compactPoolFn)
		_shi_compactPoolFn(pool, 0xffff);
done:
	return before - pool->size;
}

VA(0x008d9a80, 0xde)
unsigned long __stdcall MemPoolPreAllocate(t_pool* pool, unsigned long size, int kind)
{
	unsigned short page_kind;
	unsigned long got;

	CHECK_POOL(pool, -1);
	SmartHeap_malloc = 1;
	switch (kind)
	{
	case 1:
		page_kind = PAGE_FIXED_SIZE;
		if (!pool->fixed_size)
		{
			_shi_invokeErrorHandler1(pool, ERROR_ALLOC_ZERO);
			return -1;
		}
		break;
	default:
		page_kind = PAGE_FREE;
		break;
	}
	LOCK_POOL(pool, -1);
	got = shi_addPages(pool, page_kind, size);
	UNLOCK_POOL(pool);
	return got;
}

VA(0x008d9b60, 0x60)
unsigned long shi_addPages(t_pool* pool, unsigned short kind, unsigned long size)
{
	unsigned long got = 0;

	while (got < size)
	{
		t_page* page = _shi_newPage(pool, kind, kind == PAGE_FREE ? SMALLEST_PAGE : pool->page_size, 0, 0);

		if (!page)
			break;
		got += _shi_sysSize(page);
	}
	return got;
}

/* Finds room for more page headers: behind those in the pool, behind those in the last block of them, or in a new block. */
VA(0x008d9bc0, 0x1e5)
int __fastcall _shi_initPageHeaders(t_pool* pool)
{
	t_page_header* end = 0;
	unsigned long before = 0;
	unsigned long length;
	t_page_header* header = 0;
	void** block = 0;
	t_page_header* free;

	if (pool->first_header.page)
	{
		before = _shi_sysSize(pool);
		if (before < LARGEST_PAGE)
		{
			length = before + (before & 0xffff);
			length = min(length, LARGEST_PAGE);
			if (_shi_sysResizePool(pool, pool, length, pool->flags | REGION_ONE_PAGE))
			{
				header = &pool->first_header + 1 + HEADERS_IN_POOL(before);
				pool->size -= before;
			}
		}
	}
	else
	{
		length = _shi_sysSize(pool);
		header = &pool->first_header;
		pool->size -= length;
	}
	if (header)
	{
		length = _shi_sysSize(pool);
		end = &pool->first_header + HEADERS_IN_POOL(length);
	}
	else
	{
		block = pool->header_blocks;
		if (block && (before = _shi_sysSize(block)) < LARGEST_PAGE
			&& _shi_sysResizePool(pool, block, length = before + (unsigned short)before, pool->flags | REGION_ONE_PAGE))
			header = (t_page_header*)((char*)block + 0x14) + HEADERS_IN_BLOCK(before);
		else
		{
			before = 0;
			length = SMALLEST_PAGE;
			while ((block = _shi_sysAllocPool(pool, length, pool->flags | REGION_ONE_PAGE)) == 0)
				if (!_shi_invokeErrorHandler1(pool, ERROR_OUT_OF_MEMORY))
					return pool->free_headers != 0;
			*block = pool->header_blocks;
			pool->header_blocks = block;
			header = (t_page_header*)(block + 1);
		}
	}
	if (!end)
	{
		pool->size -= before;
		length = _shi_sysSize(block);
		end = (t_page_header*)(block + 1) + HEADERS_IN_BLOCK(length);
	}
	pool->size += length;
	free = pool->free_headers;
	do
	{
		header->flags |= 0x7000;
		header->next = free;
		free = header;
	}
	while (header++ < end);
	pool->free_headers = free;
	return 1;
}

VA(0x008d9db0, 0x27)
t_page_header* __fastcall shi_allocPageHeader(t_pool* pool)
{
	t_page_header* header;

	if (!pool->free_headers && !_shi_initPageHeaders(pool))
		return 0;
	header = pool->free_headers;
	pool->free_headers = header->next;
	header->page = (t_page*)-1;
	return header;
}

VA(0x008d9de0, 0xa)
void __fastcall shi_freePageHeader(t_pool* pool, t_page_header* header)
{
	header->next = pool->free_headers;
	pool->free_headers = header;
}

/* A page of a kind, from those that the pool keeps free or from Windows. */
VA(0x008d9df0, 0x2d4)
t_page* __fastcall _shi_newPage(t_pool* pool, unsigned short kind, unsigned long size, unsigned int flags,
	unsigned long small_size)
{
	t_page* page;
	t_page_header* header;
	t_page_header* first;
	unsigned long length;
	unsigned short largest;
	int is_new = 0;

	if (kind != PAGE_FREE && pool->grow_increment && !pool->pages[PAGE_FREE] && size <= SMALLEST_PAGE)
		shi_addPages(pool, PAGE_FREE, pool->grow_increment);
	if (kind != PAGE_FREE && pool->pages[PAGE_FREE])
	{
		header = pool->pages[PAGE_FREE]->next;
		page = header->page;
		length = _shi_sysSize(page);
		if (kind != PAGE_SMALL_SIZE && size > length)
			goto new_page;
		if (header == header->next)
			pool->pages[PAGE_FREE] = 0;
		else
			UNLINK(header)
		if (flags & BLOCK_ZERO)
			memset(page + 1, 0, length - sizeof(t_page));
		pool->free_size -= length;
	}
	else
	{
new_page:
		if (ROUND_TO_PAGE(size) + pool->size > pool->ceiling)
		{
			_shi_invokeErrorHandler1(pool, ERROR_EXCEEDED_CEILING);
			return 0;
		}
		page = _shi_sysAllocPool(pool, size,
			pool->flags | (kind == PAGE_EXTERNAL ? (flags & BLOCK_ZERO | 0x20) << 8 : REGION_ONE_PAGE));
		if (!page)
			return 0;
		is_new = 1;
	}
	page->pool = pool;
	page->used = 0;
	page->magic = kind | PAGE_MAGIC;
	length = _shi_sysSize(page);
	switch (kind)
	{
	case PAGE_FREE:
		break;
	case PAGE_SMALL_SIZE:
		largest = shi_initPageSmallSize(page, length, small_size);
		break;
	case PAGE_SMALL:
		largest = shi_initPageSmall(page, length);
		break;
	case PAGE_FIXED_SIZE:
		largest = _shi_initPageFS(pool, page, length);
		break;
	case PAGE_EXTERNAL:
		largest = _shi_initPageExternal(page, flags);
		break;
	default:
		largest = _shi_initPageVariable(page, (unsigned short)length);
		break;
	}
	if (is_new)
		header = shi_allocPageHeader(pool);
	if (header)
	{
		page->header = header;
		header->page = page;
		header->largest = largest;
		header->flags = (kind | 0xfff8) << 12;
		first = pool->pages[kind];
		ADD_TO_RING(header, first)
		pool->pages[kind] = header;
		if (kind == PAGE_SMALL_SIZE)
		{
			t_page* first_page = pool->small_free[small_size];

			if (first_page)
				LINK(page, first_page)
			else
				page->next = page->previous = page;
			pool->small_free[small_size] = page;
		}
		if (is_new)
			pool->size += _shi_sysSize(page);
	}
	else
	{
		page->magic = 0;
		_shi_sysFreePool(page->pool, page);
		page = 0;
	}
	return page;
}

/* Returns whether the page is gone: the pool may keep it for later. */
VA(0x008da0d0, 0x171)
int __fastcall _shi_deletePage(t_page* page, int always)
{
	t_page_header* header = page->header;
	t_pool* pool = page->pool;
	unsigned short kind = page->magic & PAGE_KIND_MASK;
	int gone = 0;
	unsigned long length;

	if (header == header->next)
		pool->pages[kind] = 0;
	else
	{
		UNLINK(header)
		if (pool->pages[kind] == header)
			pool->pages[kind] = header->next;
	}
	if (kind == PAGE_SMALL_SIZE)
	{
		if (page->next == page)
			page->pool->small_free[page->small_size] = 0;
		else
		{
			if (page->pool->small_free[page->small_size] == page)
				page->pool->small_free[page->small_size] = page->next;
			UNLINK(page)
		}
	}
	page->used = 0;
	page->magic = PAGE_MAGIC | PAGE_FREE;
	header->flags = header->flags & 0xefff | 0x6000;
	length = _shi_sysSize(page);
	if (kind == PAGE_EXTERNAL && length > LARGEST_PAGE)
		gone = 1;
	if (!gone && (pool->size - length <= pool->floor || (!always && pool->free_size + length <= pool->free_limit)))
	{
		t_page_header* first = pool->pages[PAGE_FREE];

		if (!first)
		{
			header->next = header->previous = header;
			pool->pages[PAGE_FREE] = header;
		}
		else
			LINK(header, first)
		pool->free_size += length;
		return 0;
	}
	shi_freePageHeader(pool, header);
	pool->size -= length;
	page->magic = 0;
	_shi_sysFreePool(page->pool, page);
	return 1;
}

VA(0x008da250, 0x17)
unsigned short __fastcall _shi_initPageExternal(t_page* page, unsigned int flags)
{
	page->used = 1;
	*(unsigned char*)&page->end = flags & BLOCK_MOVEABLE;
	page->free = 0;
	return 0;
}

VA(0x008da270, 0xa6)
void* __fastcall _shi_allocExternal(t_pool* pool, unsigned int flags, unsigned long size)
{
	t_page* page;

	size += sizeof(t_page);
	while ((page = _shi_newPage(pool, PAGE_EXTERNAL, size, flags, 0)) == 0)
	{
		unsigned long freed = _shi_shrinkPool(pool);

		if (ROUND_TO_PAGE(size) + pool->size > pool->ceiling
			|| (!freed && !_shi_invokeErrorHandler1(pool, ERROR_OUT_OF_MEMORY)))
			return 0;
	}
	return page ? page + 1 : 0;
}

VA(0x008da320, 0x17)
void __fastcall _shi_freeExternal(void* block, int* page_freed)
{
	*page_freed = _shi_deletePage(PAGE_OF(block), 0);
}

VA(0x008da340, 0x26)
unsigned short __fastcall _shi_initPageFS(t_pool* pool, t_page* page, unsigned long length)
{
	page->free = 0;
	page->end = FIRST_FIXED(page);
	_shi_initLinksFS(page, pool->fixed_size, length);
	return 1;
}

/* Every free block begins with the address of the next. */
VA(0x008da370, 0x59)
void __fastcall _shi_initLinksFS(t_page* page, unsigned short size, unsigned long length)
{
	char* first = page->end;
	char* last;
	char* at;

	page->free = first;
	length += (char*)page - first;
	page->end = first + (unsigned short)length - (unsigned short)length % size;
	last = page->end - size;
	for (at = first; at < last; at += size)
		*(void**)at = at + size;
	*(void**)at = 0;
}

/* Dropped: nothing in the program calls it. */
void* __stdcall MemAllocFS(t_pool* pool)
{
	void* block;

	CHECK_POOL(pool, 0);
	LOCK_POOL(pool, 0);
	block = _shi_allocFS(pool);
	UNLOCK_POOL(pool);
	return block;
}

/* Dropped: only MemAllocFS calls it. */
static __inline void* take_fixed(t_page* page)
{
	void* block = page->free;

	if (block)
	{
		page->free = *(void**)block;
		page->used++;
	}
	return block;
}

void* __fastcall _shi_allocFS(t_pool* pool)
{
	t_page_header* header = pool->pages[PAGE_FIXED_SIZE];
	t_page_header* first = header;
	unsigned short size;
	void* block;

	if (!header)
		goto grow;
again:
	if (header->largest)
	{
		block = take_fixed(header->page);
		if (block)
		{
			pool->pages[PAGE_FIXED_SIZE] = header;
			return block;
		}
		header->largest = 0;
	}
	header = header->next;
	if (header != first)
		goto again;
grow:
	if (!pool->fixed_size)
	{
		_shi_invokeErrorHandler1(pool, ERROR_ALLOC_ZERO);
		return 0;
	}
	size = pool->page_size;
	while (!_shi_newPage(pool, PAGE_FIXED_SIZE, size, 0, 0))
		if (pool->size + size > pool->ceiling || !_shi_invokeErrorHandler1(pool, ERROR_OUT_OF_MEMORY))
			return 0;
	header = pool->pages[PAGE_FIXED_SIZE];
	first = header->next;
	goto again;
}

/* Dropped: nothing in the program calls it. */
int __stdcall MemFreeFS(void* block)
{
	t_page* page;
	t_pool* pool;
	int page_freed;

	if (PAGE_OF(block)->magic != (PAGE_MAGIC | PAGE_FIXED_SIZE))
	{
		_shi_invokeErrorHandler1(block, ERROR_BAD_POINTER);
		return 0;
	}
	page = PAGE_OF(block);
	pool = page->pool;
	page_freed = 0;
	LOCK_POOL(pool, 0);
	if (!page->free)
		page->header->largest = 1;
	*(void**)block = page->free;
	page->free = block;
	if (!--page->used)
		page_freed = _shi_deletePage(page, 0);
	if (!page_freed)
		UNLOCK_POOL(pool);
	return 1;
}

VA(0x008da3d0, 0x3c)
void __fastcall _shi_freeFS(void* block, int* page_freed)
{
	t_page* page = PAGE_OF(block);

	if (!page->free)
		page->header->largest = 1;
	*(void**)block = page->free;
	page->free = block;
	if (!--page->used)
		*page_freed = _shi_deletePage(page, 0);
}

VA(0x008da410, 0x87)
unsigned short __fastcall _shi_initPageVariable(t_page* page, unsigned short length)
{
	t_variable* first = (t_variable*)FIRST_VARIABLE(page);
	t_variable* last = BLOCK_AT(first,
		(unsigned short)(length + (char*)page - (char*)first - sizeof(t_variable)) & 0xfffc);
	unsigned short size;
	unsigned short small_size;

	last->word = VARIABLE_USED;
	page->free = first;
	last->next = last->previous = last;
	page->end = (char*)last;
	*(unsigned short*)&page->unused = SHORTEST_BLOCK;
	if ((page->magic & PAGE_KIND_MASK) != PAGE_MOVEABLE)
	{
		small_size = page->pool->small_size >> 2;
		if (small_size > SHORTEST_BLOCK)
			*(unsigned short*)&page->unused = small_size + 3 & 0xfffc;
	}
	size = PAGE_OFFSET(last, first);
	LENGTH_BEFORE(last) = size;
	first->word = size | VARIABLE_PREVIOUS_USED;
	LINK(first, last)
	return LENGTH(first);
}

VA(0x008da4a0, 0x10)
unsigned short __fastcall shi_initPageSmall(t_page* page, unsigned long length)
{
	page->unused = FIRST_SMALL(page);
	page->end = (char*)page + length;
	return 1;
}

VA(0x008da4b0, 0x39)
unsigned short __fastcall shi_initPageSmallSize(t_page* page, unsigned long length, unsigned long size)
{
	unsigned long bytes = size * 4;

	page->unused = FIRST_FIXED(page);
	page->end = page->unused + ((char*)page + length - page->unused) / bytes * bytes;
	page->small_size = size;
	page->free = 0;
	return 1;
}

VA(0x008da4f0, 0xcf)
void* __stdcall MemAllocPtr(t_pool* pool, unsigned long size, unsigned int flags)
{
	void* block;

	CHECK_POOL(pool, 0);
	LOCK_POOL(pool, 0);
	if (size <= pool->small_size)
		block = pool->allocate_small(pool, flags, size);
	else if (size <= pool->page_size >> 2)
		block = _shi_allocVar(pool, flags & ~BLOCK_MOVEABLE, size);
	else
		block = _shi_allocExternal(pool, flags & ~BLOCK_MOVEABLE, size);
	UNLOCK_POOL(pool);
	return block;
}

/*
 * Dropped: only MemPoolSetSmallBlockAllocator knows it. A small block with its size in the byte in front, 4 * n + 3 bytes long. What
 * is left of a page that is full becomes a free block.
 */
void* __fastcall shi_allocSmall(t_pool* pool, unsigned int flags, unsigned long size)
{
	unsigned long units;
	unsigned short length;
	t_page_header* header;
	t_page* page;
	void* block;

	if ((unsigned short)size < 4)
		size = 4;
	units = (unsigned short)size >> 2;
	block = pool->small_free[units];
	if (block)
	{
		page = PAGE_OF(block);
		pool->small_free[units] = *(void**)block;
		page->used++;
		if (flags & BLOCK_ZERO)
			memset(block, 0, units * 4 + 3);
		return block;
	}
	length = units * 4 + 4;
	header = pool->pages[PAGE_SMALL];
	if (header)
	{
		page = header->page;
		if ((unsigned short)(page->end - page->unused) >= length)
			goto found;
	}
	if (header && header->largest && page->unused != page->end)
	{
		if (page->end - page->unused >= 8U)
		{
			int page_freed = 0;
			int rest = page->end - page->unused - 4 >> 2;

			block = page->unused;
			((unsigned char*)block)[-1] = rest;
			page->used++;
			shi_freeSmall(block, &page_freed);
			page->unused += rest * 4 + 4;
		}
		header->largest = 0;
	}
	if (!(flags & BLOCK_NO_GROW) && _shi_newPage(pool, PAGE_SMALL, LARGEST_PAGE, 0, 0))
	{
		page = pool->pages[PAGE_SMALL]->page;
found:
		block = page->unused;
		((unsigned char*)block)[-1] = units;
		page->unused += length;
		page->used++;
		if (flags & BLOCK_ZERO)
			memset(block, 0, units * 4 + 3);
		return block;
	}
	return _shi_allocVar(pool, flags & ~BLOCK_MOVEABLE, size);
}

/* Dropped: only shi_allocSmall and MemPoolSetSmallBlockAllocator know it. */
void __fastcall shi_freeSmall(void* block, int* page_freed)
{
	unsigned int units = ((unsigned char*)block)[-1];
	t_page* page = PAGE_OF(block);
	void** first = &page->pool->small_free[units];

	*(void**)block = *first;
	*first = block;
	page->used--;
}

/* Dropped: nothing in the program calls it. */
int __stdcall MemPoolSetSmallBlockAllocator(t_pool* pool, int allocator)
{
	switch (allocator)
	{
	case 0:
		return MemPoolSetSmallBlockSize(pool, 0);
	case 1:
		if (pool->allocate_small == shi_allocSmall)
			return 1;
	case 2:
		if (pool->allocate_small == shi_allocSmallSize)
			return 1;
	}
	return 0;
}

/* Dropped: nothing in the program calls it. */
void __stdcall MemPoolSetHighThreads(t_pool* pool, int high)
{
	shi_highThreads = high;
}

VA(0x008da5c0, 0x1)
static void __fastcall shi_freeNothing(void* block, int* page_freed)
{
}

/* A small block from a page that has blocks of this size alone. */
VA(0x008da5d0, 0x182)
void* __fastcall shi_allocSmallSize(t_pool* pool, unsigned int flags, unsigned long size)
{
	t_page* grown = 0;
	unsigned long units = (unsigned short)(size + 3) >> 2;
	unsigned long bytes;
	char* at;
	t_page* first;
	t_page* page;
	void* block;

	for (;;)
	{
		first = pool->small_free[units];
		page = pool->small_free[units];
		if (page)
			do
			{
				block = page->free;
				if (block)
				{
					page->free = *(void**)block;
					goto found;
				}
				if (page->unused < page->end)
				{
					block = page->unused;
					page->unused += units * 4;
					goto found;
				}
				if (!grown && _shi_sysSize(page) < LARGEST_PAGE)
					grown = page;
				page = page->next;
			}
			while (page != first);
		if (!units)
		{
			units = 1;
			continue;
		}
		if (grown)
		{
			unsigned long before = _shi_sysSize(grown);
			unsigned long length;

			if (_shi_sysResizePool(pool, grown, before + SMALLEST_PAGE, REGION_ONE_PAGE)
				&& (length = _shi_sysSize(grown)) > before)
			{
				at = grown->unused;
				bytes = units * 4;
				grown->end = at + ((char*)grown + length - at) / bytes * bytes;
				pool->small_free[units] = grown;
				continue;
			}
		}
		if (flags & BLOCK_NO_GROW || !_shi_newPage(pool, PAGE_SMALL_SIZE, SMALLEST_PAGE, 0, units))
			return _shi_allocVar(pool, flags & ~BLOCK_MOVEABLE, size);
	}
found:
	pool->small_free[units] = page;
	page->used++;
	if (flags & BLOCK_ZERO)
		memset(block, 0, units << 2);
	return block;
}

VA(0x008da760, 0x2d)
void __fastcall shi_freeSmallSize(void* block, int* page_freed)
{
	t_page* page = PAGE_OF(block);

	*(void**)block = page->free;
	page->free = block;
	if (!--page->used)
		*page_freed = _shi_deletePage(page, 0);
}

VA(0x008da790, 0x13f)
void* __fastcall _shi_allocVar(t_pool* pool, unsigned int flags, unsigned long size)
{
	unsigned short kind = flags & BLOCK_MOVEABLE;
	t_page_header* header;
	t_page_header* first;
	void* block;
	unsigned short length = (unsigned short)(size + 5) & 0xfffc;

	length = max(length, SHORTEST_BLOCK);
	header = pool->pages[kind];
	if (!header)
		goto grow;
	first = header;
again:
	if (length <= header->largest && (block = _shi_allocBlock(header->page, length, flags)) != 0)
	{
		pool->pages[kind] = header;
		return block;
	}
	header = header->next;
	if (header != first)
		goto again;
grow:
	if (flags & BLOCK_MOVEABLE && !(flags & BLOCK_NO_COMPACT) && _shi_compactPoolFn && _shi_compactPoolFn(pool, length) >= length)
	{
		flags |= BLOCK_NO_COMPACT;
		goto search_first;
	}
	if (!(flags & BLOCK_NO_GROW) && _shi_newPage(pool, kind, pool->page_size, 0, 0))
	{
search_first:
		header = pool->pages[kind];
		first = header->next;
		goto again;
	}
	if (!(flags & BLOCK_NO_EXTERNAL) && (unsigned short)ROUND_TO_PAGE(length) + pool->size <= pool->ceiling)
		return _shi_allocExternal(pool, flags, length);
	return 0;
}

VA(0x008da8d0, 0x1c8)
void* __fastcall _shi_allocBlock(t_page* page, unsigned short length, unsigned int flags)
{
	t_variable* at = page->free;
	t_variable* first = at;
	unsigned short largest = 0;
	t_variable* block;
	t_variable* last;
	unsigned short rest;

	for (rest = at->word; rest < length; rest = at->word)
	{
		if (rest > largest)
			largest = rest;
		at = at->next;
		if (at == first
			&& (!(flags & BLOCK_MOVEABLE) || flags & BLOCK_NO_COMPACT || !_shi_compactPageFn
				|| (largest = _shi_compactPageFn(page, length, 0)) < length || (at = page->free) == 0))
		{
			page->header->largest = largest & 0xfffc;
			return 0;
		}
	}
	rest &= 0xfffc;
	if ((rest -= length) < (flags & 0x4000 ? SHORTEST_BLOCK : *(unsigned short*)&page->unused))
	{
		block = at;
		at = at->next;
		UNLINK(block)
		block->word |= VARIABLE_USED;
		length = LENGTH(block);
		BLOCK_AT(block, length)->word |= VARIABLE_PREVIOUS_USED;
	}
	else if (flags & (BLOCK_MOVEABLE | BLOCK_RESIZEABLE))
	{
		block = at;
		block->word = block->word & VARIABLE_PREVIOUS_USED | length | VARIABLE_USED;
		UNLINK(block)
		at = BLOCK_AT(at, length);
		LENGTH_BEFORE(BLOCK_AT(at, rest)) = rest;
		at->word = rest | VARIABLE_PREVIOUS_USED;
		last = (t_variable*)page->end;
		LINK(at, last)
	}
	else
	{
		block = BLOCK_AT(at, rest);
		LENGTH_BEFORE(block) = rest;
		at->word = rest | VARIABLE_PREVIOUS_USED;
		at = at->next;
		BLOCK_AT(block, length)->word |= VARIABLE_PREVIOUS_USED;
		block->word = length | VARIABLE_USED;
	}
	page->free = at;
	if (flags & BLOCK_ZERO)
		memset(&block->next, 0, length - sizeof block->word);
	if (flags & BLOCK_MOVEABLE && at->next == at->previous)
	{
		page->header->largest = LENGTH(((t_variable*)page->end)->next);
		page->header->flags |= 0x8000;
	}
	page->used++;
	return &block->next;
}

VA(0x008daaa0, 0xc4)
int __stdcall MemFreePtr(void* block)
{
	t_pool* pool;
	int page_freed;

	if (!HAS_PAGE_MAGIC(PAGE_OF(block)))
	{
		_shi_invokeErrorHandler1(block, ERROR_BAD_POINTER);
		return 0;
	}
	pool = PAGE_OF(block)->pool;
	page_freed = 0;
	LOCK_POOL(pool, 0);
	_shi_freeFns[PAGE_OF(block)->magic & PAGE_KIND_MASK](block, &page_freed);
	UNLOCK_POOL(pool);
	return 1;
}

VA(0x008dab70, 0xf8)
void __fastcall _shi_freeVar(void* block, int* page_freed)
{
	t_variable* at = (t_variable*)((unsigned short*)block - 1);
	t_page* page = PAGE_OF(at);
	t_variable* next;
	int alone = 1;

	if (!(at->word & VARIABLE_PREVIOUS_USED))
	{
		t_variable* freed = at;

		at = BLOCK_AT(at, -(int)LENGTH_BEFORE(at));
		at->word += LENGTH(freed);
		alone = 0;
	}
	else
		at->word &= ~VARIABLE_USED;
	next = BLOCK_AT(at, LENGTH(at));
	if (!(next->word & VARIABLE_USED))
	{
		at->word += LENGTH(next);
		if (next == page->free)
			page->free = at;
		UNLINK(next)
		next = BLOCK_AT(at, LENGTH(at));
	}
	LENGTH_BEFORE(next) = LENGTH(at);
	if (LENGTH_BEFORE(next) > page->header->largest)
		page->header->largest = LENGTH(at);
	next->word &= ~VARIABLE_PREVIOUS_USED;
	if (alone)
	{
		t_variable* last = (t_variable*)page->end;

		if (last->next != last)
			page->header->flags &= 0x7fff;
		last = (t_variable*)page->end;
		LINK(at, last)
	}
	if (!--page->used)
		*page_freed = _shi_deletePage(page, 0);
}

VA(0x008dac70, 0x139)
void* __stdcall MemReAllocPtr(void* block, unsigned long size, unsigned int flags)
{
	t_pool* pool;
	int in_place;
	unsigned short kept;

	if (!HAS_PAGE_MAGIC(PAGE_OF(block)))
	{
		_shi_invokeErrorHandler1(block, ERROR_BAD_POINTER);
		return 0;
	}
	pool = PAGE_OF(block)->pool;
	LOCK_POOL(pool, 0);
	in_place = flags & BLOCK_IN_PLACE;
	kept = _shi_resizeAny(in_place ? 0 : &block, block, size, flags);
	UNLOCK_POOL(pool);
	if (!kept)
		return block;
	if (!in_place)
	{
		void* moved = MemAllocPtr(pool, size, flags);

		if (moved)
		{
			memcpy(moved, block, kept);
			MemFreePtr(block);
		}
		return moved;
	}
	if (size)
		_shi_invokeErrorHandler1(pool, ERROR_RESIZE_FAILED);
	return 0;
}

/* Returns how many bytes the caller has to copy to a new block, or 0 if there is nothing left to do. */
VA(0x008dadb0, 0x298)
unsigned short __fastcall _shi_resizeAny(void** moved, void* block, unsigned long size, unsigned int flags)
{
	t_page* page = PAGE_OF(block);

	if (!size)
	{
		_shi_invokeErrorHandler1(page->pool, ERROR_ALLOC_ZERO);
		if (moved)
		{
			*moved = 0;
			return 0;
		}
		return 1;
	}
	switch (page->magic & PAGE_KIND_MASK)
	{
	case PAGE_SMALL:
	case PAGE_SMALL_SIZE:
	{
		unsigned long units;
		unsigned long wanted;
		unsigned short before;
		int fits;

		if ((page->magic & PAGE_KIND_MASK) == PAGE_SMALL)
		{
			units = ((unsigned char*)block)[-1];
			before = (unsigned short)(units * 4 + 3);
			wanted = max(size, 4) >> 2;
		}
		else
		{
			units = page->small_size;
			before = (unsigned short)(units * 4);
			wanted = (unsigned short)(size + 3) >> 2;
		}
		if (flags & BLOCK_IN_PLACE)
			fits = before >= size;
		else
			fits = size <= page->pool->small_size && units == wanted;
		if (fits)
		{
			if (flags & BLOCK_ZERO && (unsigned short)size < before)
				memset((char*)block + (unsigned short)size, 0, before - (unsigned short)size);
			break;
		}
		return (unsigned short)min(size, before);
	}
	case PAGE_VARIABLE:
	case PAGE_MOVEABLE:
	{
		t_variable* at = (t_variable*)((unsigned short*)block - 1);
		unsigned short before = USED_LENGTH(at) - 2;

		if (at->word & VARIABLE_MOVEABLE)
			before -= 6;
		if (size > before && size > page->pool->page_size >> 2)
			return before;
		if (!_shi_resizeVar(at, (unsigned short)size))
			return before;
		if (flags & BLOCK_ZERO)
		{
			unsigned short length = USED_LENGTH(at) - 2;

			if ((unsigned short)size > before)
				memset((char*)block + before, 0, length - before);
			else if ((unsigned short)size < length)
				memset((char*)block + (unsigned short)size, 0, length - (unsigned short)size);
		}
		break;
	}
	case PAGE_FIXED_SIZE:
	{
		unsigned short before = page->pool->fixed_size;

		if (size > before)
			return before;
		if (flags & BLOCK_ZERO && (unsigned short)size < before)
			memset((char*)block + (unsigned short)size, 0, before - (unsigned short)size);
		break;
	}
	case PAGE_EXTERNAL:
		if (moved && size <= page->pool->page_size >> 2)
		{
			unsigned long before = MemSizePtr(block);

			return (unsigned short)min(size, before);
		}
		if (!_shi_resizeExternal(page, moved, size, flags) && !moved)
			return 1;
		break;
	default:
		return moved ? (*moved = 0, 0) : 1;
	}
	return 0;
}

VA(0x008db050, 0xf7)
int __fastcall _shi_resizeExternal(t_page* page, void** moved, unsigned long size, unsigned int flags)
{
	int done = 1;
	t_page_header* header = page->header;
	t_pool* pool = page->pool;
	unsigned long before = _shi_sysSize(page);
	unsigned long region_flags;
	t_page* resized;

	size += sizeof(t_page);
	region_flags = pool->flags | (flags & (BLOCK_ZERO | BLOCK_RESIZEABLE)) << 8;
	if (moved)
	{
		while ((resized = _shi_sysReallocPool(pool, page, size, region_flags | REGION_TOP_DOWN)) == 0)
			if (!_shi_invokeErrorHandler1(pool, ERROR_OUT_OF_MEMORY))
				break;
		if (!resized)
		{
			done = 0;
			*moved = 0;
		}
	}
	else if (_shi_sysResizePool(pool, page, size, region_flags | REGION_TOP_DOWN))
		resized = page;
	else
		done = 0;
	if (done)
	{
		if (resized != page)
		{
			header->page = resized;
			*moved = resized + 1;
		}
		pool->size += _shi_sysSize(resized) - before;
	}
	return done;
}

/* Makes a block shorter or longer in its place. Both parts end with cutting off what is left, unless that is too little to stand as
 * a free block. Chosen for the match, not proven: the jump into the other part, and the sum in the comparison. */
VA(0x008db150, 0x1cb)
int __fastcall _shi_resizeVar(t_variable* block, unsigned short size)
{
	unsigned short before = USED_LENGTH(block);
	unsigned short rest;
	t_variable* next;
	t_variable* last;
	t_page_segment* segment;

	size = size + 5 & 0xfffc;
	size = max(size, SHORTEST_BLOCK);
	if (size <= before)
	{
		if ((rest = before - size) < SHORTEST_FREE(block, &SEGMENT_OF(block)->page))
			goto done;
		next = BLOCK_AT(block, before);
		if (!(next->word & VARIABLE_USED))
		{
			rest += LENGTH(next);
			if (next == SEGMENT_OF(block)->page.free)
				SEGMENT_OF(block)->page.free = next->next;
			UNLINK(next)
		}
		segment = SEGMENT_OF(block);
		if (rest > segment->page.header->largest)
			segment->page.header->largest = rest;
		goto split;
	}
	else
	{
		next = BLOCK_AT(block, before);
		if (next->word & VARIABLE_USED || size > before + LENGTH(next))
			return 0;
		if (next == SEGMENT_OF(block)->page.free)
			SEGMENT_OF(block)->page.free = next->next;
		UNLINK(next)
		segment = SEGMENT_OF(block);
		if ((rest = before - size + LENGTH(next)) >= SHORTEST_FREE(block, &segment->page))
		{
split:
			block->word = block->word & (VARIABLE_MOVEABLE | VARIABLE_PREVIOUS_USED | VARIABLE_USED) | size;
			next = BLOCK_AT(block, size);
			next->word = rest | VARIABLE_PREVIOUS_USED;
			last = (t_variable*)segment->page.end;
			LINK(next, last)
			next = BLOCK_AT(next, rest);
			next->word &= ~VARIABLE_PREVIOUS_USED;
			LENGTH_BEFORE(next) = rest;
		}
		else
		{
			block->word += LENGTH(next);
			BLOCK_AT(next, LENGTH(next))->word |= VARIABLE_PREVIOUS_USED;
		}
	}
done:
	return 1;
}

VA(0x008db320, 0xb0)
unsigned long __stdcall MemSizePtr(void* block)
{
	if (!HAS_PAGE_MAGIC(PAGE_OF(block)))
	{
		_shi_invokeErrorHandler1(block, ERROR_BAD_POINTER);
		return -1;
	}
	switch (PAGE_OF(block)->magic & PAGE_KIND_MASK)
	{
	case PAGE_SMALL:
		return ((unsigned char*)block)[-1] * 4 + 3;
	case PAGE_SMALL_SIZE:
		return PAGE_OF(block)->small_size * 4;
	case PAGE_VARIABLE:
	case PAGE_MOVEABLE:
	{
		unsigned short word = ((unsigned short*)block)[-1];
		unsigned long size = (word & 0x7ffc) - 2;

		if (word & VARIABLE_MOVEABLE)
			size -= 6;
		return size;
	}
	case PAGE_FIXED_SIZE:
		return PAGE_OF(block)->pool->fixed_size;
	case PAGE_EXTERNAL:
		return _shi_sysSize(PAGE_OF(block)) - sizeof(t_page);
	default:
		return -1;
	}
}
