/* What a pool holds: its size, and the walk through all of its blocks. */
#include "shi.h"

/* How far the last byte of a page lies behind its start, with some bytes more. */
#define LAST_OFFSET(page, more) ((unsigned short)((page)->end - (char*)(page) + (more) - 1))

int __fastcall _shi_walkPoolExternal(t_page* page, t_pool_entry* entry);
int __fastcall shi_walkPoolSmall(t_page* page, t_pool_entry* entry, int check);
int __fastcall shi_walkPoolSmallSize(t_page* page, t_pool_entry* entry, int check);
int __fastcall _shi_walkPoolVar(t_page* page, t_pool_entry* entry);
int __fastcall _shi_walkPoolFS(t_page* page, t_pool_entry* entry, int check);

/* Dropped here: MemVersion. */

VA(0x008db3d0, 0x24)
unsigned long __stdcall MemPoolSize(t_pool* pool)
{
	CHECK_POOL(pool, -1);
	return pool->size;
}

/* Dropped here: MemPoolCount, _shi_poolCount. */

VA(0x008db400, 0xae)
int __stdcall MemPoolWalk(t_pool* pool, t_pool_entry* entry)
{
	int result;

	CHECK_POOL(pool, WALK_CORRUPT);
	if (!entry->entry)
		entry->pool = pool;
	LOCK_POOL(pool, WALK_CORRUPT);
	result = _shi_walkPool(pool, entry, 1, 0);
	UNLOCK_POOL(pool);
	return result;
}

VA(0x008db4b0, 0x170)
int __fastcall _shi_walkPool(t_pool* pool, t_pool_entry* entry, int check, int from_page)
{
	t_page_header* header;
	t_page* page;
	unsigned short kind;
	int result;

	if (!entry->entry && !from_page)
	{
		header = pool->pages[0];
		kind = 0;
		entry->walked = pool;
	}
	else
	{
		header = entry->page;
		kind = (header->flags >> 12) & PAGE_KIND_MASK;
	}
	for (;;)
	{
		while (!header)
		{
			if (++kind == PAGE_KINDS)
				return WALK_END;
			header = pool->pages[kind];
		}
		page = header->page;
		switch (kind)
		{
		case PAGE_SMALL:
			result = shi_walkPoolSmall(page, entry, check);
			break;
		case PAGE_SMALL_SIZE:
			result = shi_walkPoolSmallSize(page, entry, check);
			break;
		case PAGE_VARIABLE:
		case PAGE_MOVEABLE:
			result = _shi_walkPoolVar(page, entry);
			check = 1;
			break;
		case PAGE_FIXED_SIZE:
			result = _shi_walkPoolFS(page, entry, check);
			break;
		case PAGE_EXTERNAL:
			result = _shi_walkPoolExternal(page, entry);
			check = 1;
			break;
		case PAGE_FREE:
			if (entry->entry)
				result = WALK_END;
			else
			{
				entry->entry = page;
				entry->size = _shi_sysSize(page);
				entry->in_use = 0;
				entry->handle = 0;
				entry->locks = 0;
				result = WALK_OK;
			}
			break;
		}
		if (result)
			break;
		entry->entry = 0;
		header = header->next;
		if (header == pool->pages[kind])
			header = 0;
	}
	if (result == WALK_CORRUPT)
		_shi_invokeErrorHandler1(page->pool, ERROR_BAD_BLOCK);
	entry->page = header;
	return result;
}

VA(0x008db620, 0x8d)
int __fastcall _shi_walkPoolExternal(t_page* page, t_pool_entry* entry)
{
	if (entry->entry)
		return WALK_END;
	entry->entry = FIRST_FIXED(page);
	entry->size = _shi_sysSize(page) - sizeof(t_page);
	entry->handle = page->free;
	if (entry->handle && ((t_handle*)entry->handle)->block != entry->entry)
		return WALK_CORRUPT;
	entry->locks = page->free ? ((t_handle*)page->free)->locks : 0;
	entry->in_use = 1;
	switch (*(unsigned char*)&page->end)
	{
	case 0:
		entry->kind = 4;
		break;
	case 2:
		entry->kind = 2;
		break;
	default:
		return WALK_CORRUPT;
	}
	return WALK_OK;
}

VA(0x008db6b0, 0x111)
int __fastcall shi_walkPoolSmall(t_page* page, t_pool_entry* entry, int check)
{
	char* at;

	if (entry->entry)
	{
		if (entry->entry == page->unused)
			at = page->end;
		else
		{
			at = (char*)entry->entry + ((unsigned char*)entry->entry)[-1] * 4 + 4;
			if ((at != page->end && at < FIRST_SMALL(page)) || at > page->unused)
				return WALK_CORRUPT;
		}
	}
	else
	{
		unsigned long length = LAST_OFFSET(page, 0);

		if (!PAGE_FITS(page, length) || page->unused < FIRST_SMALL(page) || page->unused > page->end)
			return WALK_CORRUPT;
		at = FIRST_SMALL(page);
	}
	if (at == page->end)
		return WALK_END;
	if (at == page->unused)
	{
		entry->size = page->end - page->unused;
		entry->in_use = 0;
		check = 0;
	}
	else
	{
		unsigned int size = ((unsigned char*)at)[-1];

		if (size >= SMALL_SIZES)
			return WALK_CORRUPT;
		entry->size = size * 4 + 3;
	}
	entry->entry = at;
	entry->kind = 4;
	entry->handle = 0;
	entry->locks = 0;
	if (check && (entry->in_use = shi_isBlockInUseSmall(entry->walked, at)) == FREE_LIST_CORRUPT)
		return WALK_CORRUPT;
	return WALK_OK;
}

VA(0x008db7d0, 0x10f)
int __fastcall shi_walkPoolSmallSize(t_page* page, t_pool_entry* entry, int check)
{
	char* at;

	if (entry->entry)
	{
		if (entry->entry == page->unused)
			at = page->end;
		else
		{
			at = (char*)entry->entry + page->small_size * 4;
			if ((at != page->end && at < FIRST_FIXED(page)) || at > page->unused)
				return WALK_CORRUPT;
		}
	}
	else
	{
		unsigned long length = LAST_OFFSET(page, 0);

		if (!PAGE_FITS(page, length) || page->unused < FIRST_FIXED(page) || page->unused > page->end)
			return WALK_CORRUPT;
		at = FIRST_FIXED(page);
	}
	if (at == page->end)
		return WALK_END;
	if (at == page->unused)
	{
		entry->size = page->end - page->unused;
		entry->in_use = 0;
		check = 0;
	}
	else
	{
		if (page->small_size >= SMALL_SIZES)
			return WALK_CORRUPT;
		entry->size = page->small_size * 4;
	}
	entry->entry = at;
	entry->kind = 4;
	entry->handle = 0;
	entry->locks = 0;
	if (check && (entry->in_use = _shi_isBlockInUseFS(page, entry->walked, at)) == FREE_LIST_CORRUPT)
		return WALK_CORRUPT;
	return WALK_OK;
}

/* Looks for the block among the free ones. A second pointer, twice as fast, notices a list that runs in a circle. */
VA(0x008db8e0, 0x52)
int __fastcall shi_isBlockInUseSmall(t_pool* pool, void* block)
{
	void** ahead = pool->small_free[((unsigned char*)block)[-1]];
	void** at = ahead;

	while (at)
	{
		if (block == at)
			return 0;
		at = *at;
		if (at && ahead && (ahead = *ahead) && (ahead = *ahead) == at)
		{
			_shi_invokeErrorHandler1(pool, ERROR_BAD_FREE_BLOCK);
			return FREE_LIST_CORRUPT;
		}
	}
	return 1;
}

VA(0x008db940, 0x151)
int __fastcall _shi_walkPoolVar(t_page* page, t_pool_entry* entry)
{
	unsigned short* at;

	if (entry->entry)
	{
		at = (unsigned short*)entry->entry - 1;
		at = (unsigned short*)((char*)at + VARIABLE_SIZE(*at));
		if ((char*)at < FIRST_VARIABLE(page) || (char*)at > page->end)
			return WALK_CORRUPT;
	}
	else
	{
		unsigned long length = LAST_OFFSET(page, 10);

		if (!PAGE_FITS(page, length))
			return WALK_CORRUPT;
		at = (unsigned short*)FIRST_VARIABLE(page);
	}
	if ((char*)at == page->end)
		return WALK_END;
	entry->entry = at + 1;
	entry->kind = page->magic & PAGE_KIND_MASK ? 2 : 4;
	if ((entry->in_use = *at & VARIABLE_USED))
	{
		entry->size = (*at & 0x7ffc) - (*at & VARIABLE_MOVEABLE ? 6 : 0) - 2;
		entry->handle = *at & VARIABLE_MOVEABLE ? *(void**)((char*)at + (*at & 0x7ffc) - 6) : 0;
		entry->locks = *at & VARIABLE_MOVEABLE ? (*(t_handle**)((char*)at + (*at & 0x7ffc) - 6))->locks : 0;
	}
	else
	{
		entry->size = (*at & 0xfffc) - 2;
		entry->handle = 0;
		entry->locks = 0;
	}
	return WALK_OK;
}

VA(0x008dbaa0, 0xf5)
int __fastcall _shi_walkPoolFS(t_page* page, t_pool_entry* entry, int check)
{
	unsigned short size = entry->walked->fixed_size;
	char* at;

	if (entry->entry)
	{
		at = (char*)entry->entry + size;
		if ((at != page->end && at < FIRST_FIXED(page)) || at > page->end)
			return WALK_CORRUPT;
	}
	else
	{
		unsigned long length = LAST_OFFSET(page, 0);

		if (!PAGE_FITS(page, length)
			|| (page->free && ((char*)page->free < FIRST_FIXED(page) || (char*)page->free > page->end - size)))
			return WALK_CORRUPT;
		at = FIRST_FIXED(page);
	}
	if (at == page->end)
		return WALK_END;
	entry->entry = at;
	entry->kind = 1;
	entry->size = size;
	entry->handle = 0;
	entry->locks = 0;
	if (check && (entry->in_use = _shi_isBlockInUseFS(page, entry->walked, at)) == FREE_LIST_CORRUPT)
		return WALK_CORRUPT;
	return WALK_OK;
}

/* Looks for the block among the free ones of its page, which are as many as fit in it at most. */
VA(0x008dbba0, 0xa9)
int __fastcall _shi_isBlockInUseFS(t_page* page, t_pool* pool, void* block)
{
	unsigned short kind = page->magic & PAGE_KIND_MASK;
	unsigned short size = kind == PAGE_FIXED_SIZE ? pool->fixed_size : page->small_size << 2;
	char* end = kind == PAGE_FIXED_SIZE ? page->end : page->unused;
	char* free = page->free;
	char* last;
	unsigned short count;

	page++;                         /* the first block */
	last = end - size;
	count = PAGE_OFFSET(end, page) / size;
	while (free)
	{
		if (free < (char*)page || free > last || !count-- || PAGE_OFFSET(free, page) % size)
			return FREE_LIST_CORRUPT;
		if (block == free)
			return 0;
		free = *(void**)free;
	}
	return 1;
}

/* Dropped here: MemPoolInfo, MemPoolFirst, MemPoolNext, _shi_setPoolInfo. */
