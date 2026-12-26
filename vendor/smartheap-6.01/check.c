/* Looks for damage: in a whole pool, and around one block. */
#include "va.h"

#include "shi.h"

static int shi_checkBlocks(t_pool* pool);
static int __fastcall shi_validateFreeListPage(t_page* page, unsigned short kind);
static int __fastcall shi_validateFreeListsSmall(t_pool* pool);
static int __fastcall shi_validateFreeListsSmallSize(t_pool* pool);
static int __fastcall _shi_validateFreeListVar(t_page* page);
static int __fastcall _shi_validateFreeListFS(t_page* page);

VA(0x008df1e0, 0x96)
int __stdcall MemPoolCheck(t_pool* pool)
{
	int result;

	CHECK_POOL(pool, 0);
	LOCK_POOL(pool, 0);
	result = shi_checkBlocks(pool);
	UNLOCK_POOL(pool);
	return result;
}

VA(0x008df280, 0x60)
static int shi_checkBlocks(t_pool* pool)
{
	t_pool_entry entry;
	int damaged = 0;
	int result;

	entry.entry = 0;
	do
	{
		result = _shi_walkPool(pool, &entry, 0, 0);
		if (result == FREE_LIST_CORRUPT)
			damaged = 1;
	}
	while (result == WALK_OK || result == FREE_LIST_CORRUPT);
	if (result == WALK_END && !_shi_validateFreeLists(pool))
		result = WALK_CORRUPT;
	if (result)
		damaged = 1;
	return !damaged;
}

VA(0x008df2e0, 0x89)
int __fastcall _shi_validateFreeLists(t_pool* pool)
{
	t_page_header* header;
	unsigned short kind;
	int valid = 1;

	for (kind = 0; kind < PAGE_KINDS; kind++)
		if (kind != PAGE_EXTERNAL && (header = pool->pages[kind]))
		{
			do
			{
				valid = shi_validateFreeListPage(header->page, kind);
			}
			while (valid && (header = header->next) != pool->pages[kind]);
			if (!valid)
				break;
		}
	if (valid)
	{
		if (pool->allocate_small == shi_allocSmallSize)
		{
			if (!shi_validateFreeListsSmallSize(pool))
				return 0;
		}
		else if (!shi_validateFreeListsSmall(pool))
			return 0;
	}
	return valid;
}

VA(0x008df370, 0x50)
static int __fastcall shi_validateFreeListPage(t_page* page, unsigned short kind)
{
	int valid = 0;

	switch (kind)
	{
	case PAGE_VARIABLE:
	case PAGE_MOVEABLE:
		valid = _shi_validateFreeListVar(page);
		break;
	case PAGE_FIXED_SIZE:
	case PAGE_SMALL_SIZE:
		valid = _shi_validateFreeListFS(page);
		break;
	case PAGE_EXTERNAL:
	case PAGE_SMALL:
	case PAGE_FREE:
		valid = 1;
		break;
	}
	return valid;
}

/* Lets the search for a block find a list that runs in a circle: the second block, or the first if it is the only one. */
VA(0x008df3c0, 0x42)
static int __fastcall shi_validateFreeListsSmall(t_pool* pool)
{
	unsigned int size;
	void** block;

	for (size = 0; size < SMALL_SIZES; size++)
	{
		block = pool->small_free[size];
		if (block)
		{
			if (*block)
				block = *block;
			if (shi_isBlockInUseSmall(pool, block) == FREE_LIST_CORRUPT)
				return 0;
		}
	}
	return 1;
}

/* Every page of small blocks stands in the ring of its size, and there are as many as the pool has. */
VA(0x008df410, 0x7b)
static int __fastcall shi_validateFreeListsSmallSize(t_pool* pool)
{
	t_page_header* header;
	t_page* page;
	unsigned int size;
	int pages = 0;

	for (size = 0; size < SMALL_SIZES; size++)
	{
		page = pool->small_free[size];
		if (page)
			do
			{
				if (!IS_PAGE(page) || page->small_size != size)
					return 0;
				page = page->next;
				pages++;
			}
			while (page != pool->small_free[size]);
	}
	header = pool->pages[PAGE_SMALL_SIZE];
	if (header)
		do
		{
			header = header->next;
			pages--;
		}
		while (header != pool->pages[PAGE_SMALL_SIZE]);
	return !pages;
}

VA(0x008df490, 0xc7)
static int __fastcall _shi_validateFreeListVar(t_page* page)
{
	t_variable* end = (t_variable*)page->end;
	t_variable* at = end;
	t_variable* ahead = end;
	t_variable* behind = end;
	int found = 0;

	do
	{
		if (at->next->previous != at || at->previous->next != at)
			goto damaged;
		if (at == end)
		{
			if (at->word & 0xfffc || !(at->word & VARIABLE_USED))
				goto damaged;
		}
		else if (at->word & VARIABLE_USED || !(at->word & VARIABLE_PREVIOUS_USED) || !(at->word & 0xfffc))
			goto damaged;
		if (ahead != end && (ahead = ahead->next) != end)
		{
			ahead = ahead->next;
			behind = behind->next;
			if (ahead == behind)
				goto damaged;
		}
		if (at == page->free)
			found = 1;
		at = at->next;
	}
	while (at != end);
	if (found)
		return 1;
damaged:
	_shi_invokeErrorHandler1(page->pool, ERROR_BAD_FREE_BLOCK);
	return 0;
}

VA(0x008df560, 0x34)
static int __fastcall _shi_validateFreeListFS(t_page* page)
{
	if (page->free && *(void**)page->free
		&& _shi_isBlockInUseFS(page, page->pool, *(void**)page->free) == FREE_LIST_CORRUPT)
	{
		_shi_invokeErrorHandler1(page->pool, ERROR_BAD_FREE_BLOCK);
		return 0;
	}
	return 1;
}

/* 1 for a block in use, -1 for a free one, 0 for no block of this pool. No pool stands for any. */
VA(0x008df5a0, 0x180)
int __stdcall MemCheckPtr(t_pool* pool, void* block)
{
	t_page* page;
	int result = 1;

	if (!_shi_sysValidatePtr(block, 4, 0x202))
	{
		_shi_invokeErrorHandler1(0, ERROR_BAD_POINTER);
		return 0;
	}
	if (!HAS_PAGE_MAGIC(PAGE_OF(block)))
	{
		_shi_invokeErrorHandler1(block, ERROR_BAD_POINTER);
		return 0;
	}
	page = PAGE_OF(block);
	if (!_shi_sysValidatePtr(page, sizeof(t_page), 0x1002) || !IS_PAGE(page) || (pool && pool != page->pool))
		return 0;
	pool = page->pool;
	LOCK_POOL(pool, 0);
	switch (page->magic & PAGE_KIND_MASK)
	{
	case PAGE_SMALL:
		if (!shi_isBlockInUseSmall(pool, block))
			result = -1;
		break;
	case PAGE_VARIABLE:
	case PAGE_MOVEABLE:
		if (!(((unsigned short*)block)[-1] & VARIABLE_USED))
			result = -1;
		break;
	case PAGE_FIXED_SIZE:
	case PAGE_SMALL_SIZE:
		if (!_shi_isBlockInUseFS(page, pool, block))
			result = -1;
		break;
	}
	UNLOCK_POOL(pool);
	return result;
}
