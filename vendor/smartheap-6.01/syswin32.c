/* What SmartHeap asks of Windows: memory, locks, and pools that several processes share. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shi.h"

#define SMALLEST_SHARED 0x40000

void* __fastcall shi_findSharedAddress(void* address, unsigned long size, unsigned long processes,
	unsigned long* process_ids);
void* __fastcall shi_findAddrInProcess(HANDLE process, char* at, unsigned long size, char* end, unsigned long* length);
int __fastcall shi_putSharedPoolMapping(char const* name, t_pool* pool, unsigned long processes,
	unsigned long* process_ids);
void __fastcall shi_genMutexName(t_pool* pool, char* name);

DATA_AT(0x00a88fe8)
long shi_initPoolReaders = -1;

DATA_AT(0x00a88fec)
static char const* shi_mutexMovName = "SmartHeap601MutexMovShrName";

DATA_AT(0x00ad30d0)
static CRITICAL_SECTION _shi_mutexDefpool;

DATA_AT(0x00ad30ec)
int _shi_mutexGlobalInit = 0;

DATA_AT(0x00ad30f0)
int _shi_mutexMovInit = 0;

DATA_AT(0x00ad30f4)
long _shi_mutexMovLockCount = 0;

DATA_AT(0x00ad30f8)
HANDLE shi_mutexPoolInit = 0;

DATA_AT(0x00ad30fc)
HANDLE _shi_mutexMov = 0;

DATA_AT(0x00ad3100)
static t_shared* shi_sharedPools = 0;

DATA_AT(0x00ad3104)
t_pool* shi_poolsToFree = 0;

DATA_AT(0x00ad4320)
CRITICAL_SECTION _shi_mutexGlobal;

DATA_AT(0x00ad4340)
CRITICAL_SECTION shi_mutexPoolReaders;

DATA_AT(0x00ad4360)
CRITICAL_SECTION _shi_mutexMovLock;

VA(0x008dbf70, 0x11)
void* __fastcall _shi_sysAllocNear(unsigned long size)
{
	return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size);
}

/* Dropped: nothing in the program calls it. The name is ours. */
void* __fastcall shi_sysReallocNear(void* block, unsigned long size)
{
	if (!block)
		return _shi_sysAllocNear(size);
	if (!size)
	{
		_shi_sysFreeNear(block);
		return 0;
	}
	return HeapReAlloc(GetProcessHeap(), 0, block, size);
}

VA(0x008dbf90, 0x11)
int __fastcall _shi_sysFreeNear(void* block)
{
	return HeapFree(GetProcessHeap(), 0, block);
}

/* Commits memory of a pool that has a region, else reserves and commits new memory: as much of `size` as there is. */
VA(0x008dbfb0, 0x150)
void* shi_commitOrReserve(t_pool* pool, void* address, unsigned long minimum, unsigned long* size, unsigned long flags)
{
	char* block;

	if (pool)
	{
		unsigned long left;

		if (pool == address)
			return VirtualAlloc(address, *size, MEM_COMMIT, PAGE_READWRITE);
		left = pool->reserved - pool->committed;
		if (left < minimum)
			return 0;
		*size = ROUND_TO_SEGMENT(*size);
		if (left < *size)
			*size = left;
		block = (char*)pool + pool->committed;
		if (!(pool->flags & POOL_REGION))
			block = VirtualAlloc(block, *size, MEM_COMMIT, PAGE_READWRITE);
		if (block)
		{
			if (pool->flags & POOL_VIRTUAL_LOCK)
				VirtualLock(block, *size);
			pool->committed += *size;
		}
	}
	else
	{
		unsigned long length = *size;
		unsigned long type = MEM_RESERVE | MEM_COMMIT;

		if (address)
		{
			MEMORY_BASIC_INFORMATION info;

			VirtualQuery(address, &info, sizeof info);
			if (info.State != MEM_FREE || info.RegionSize < minimum)
				return 0;
			if (info.RegionSize < *size)
				length = info.RegionSize;
		}
		if (!address && flags & REGION_TOP_DOWN)
			type |= MEM_TOP_DOWN;
		do
			block = VirtualAlloc(address, length, type, PAGE_READWRITE);
		while (!block && (length >>= 1) >= minimum);
		if (block)
			*size = length;
	}
	if (block && flags & POOL_VIRTUAL_LOCK)
		VirtualLock(block, *size);
	return block;
}

VA(0x008dc100, 0x2f)
int shi_decommitAndRelease(t_pool* pool, void* address, unsigned long size, unsigned long how, int committed)
{
	if (!shi_decommit(address, size))
		return 0;
	return shi_release(address, size, committed, 0);
}

/* Commits what is not committed yet, piece by piece if the whole fails. */
VA(0x008dc130, 0x8c)
void* shi_commit(void* address, unsigned long size)
{
	char* at = address;
	unsigned long part;
	MEMORY_BASIC_INFORMATION info;

	if (!VirtualAlloc(address, size, MEM_COMMIT, PAGE_READWRITE))
		do
		{
			VirtualQuery(at, &info, sizeof info);
			part = min(size, info.RegionSize - (at - (char*)info.BaseAddress));
			if (info.State != MEM_COMMIT && (info.State == MEM_FREE || !VirtualAlloc(at, part, MEM_COMMIT, PAGE_READWRITE)))
				return 0;
			at += part;
			size -= part;
		}
		while (size);
	return address;
}

VA(0x008dc1c0, 0x87)
int shi_decommit(void* address, unsigned long size)
{
	char* at = address;
	unsigned long part;
	MEMORY_BASIC_INFORMATION info;

	if (VirtualFree(address, size, MEM_DECOMMIT))
		return 1;
	do
	{
		VirtualQuery(at, &info, sizeof info);
		part = min(size, info.RegionSize - (at - (char*)info.BaseAddress));
		if (info.State != MEM_RESERVE && (info.State == MEM_FREE || !VirtualFree(at, part, MEM_DECOMMIT)))
			return 0;
		at += part;
		size -= part;
	}
	while (size);
	return 1;
}

/* Gives reserved memory back. It may be part of a larger reservation, whose start is only given back with all of it. */
VA(0x008dc250, 0xb7)
int shi_release(void* address, unsigned long size, int committed, unsigned long* released)
{
	char* at = address;
	MEMORY_BASIC_INFORMATION info;

	do
	{
		VirtualQuery(at, &info, sizeof info);
		if (committed && info.State == MEM_COMMIT)
		{
			if (info.AllocationBase == at)
			{
				VirtualFree(at, info.RegionSize, MEM_DECOMMIT);
				committed = 0;
				continue;
			}
		}
		else
		{
			if (info.State != MEM_RESERVE || info.BaseAddress != at)
				return 0;
			if (committed && info.AllocationBase != at)
				committed = 0;
			else
			{
				if (info.AllocationBase != at || !VirtualFree(at, 0, MEM_RELEASE))
					return 0;
				if (released)
					*released += info.RegionSize;
			}
		}
		at += info.RegionSize;
		size -= min(size, info.RegionSize);
	}
	while (size);
	return 1;
}

VA(0x008dc310, 0x24)
unsigned long shi_getPageSize(void)
{
	DATA_AT(0x00ad30e8)
	static unsigned long page_size;

	if (!page_size)
	{
		SYSTEM_INFO info;

		GetSystemInfo(&info);
		page_size = info.dwPageSize;
	}
	return page_size;
}

/* Reads one byte of each page. */
VA(0x008dc340, 0x9c)
int __fastcall _shi_sysValidatePtr(void* address, unsigned long size, int flags)
{
	int ok = 1;
	char* page = address;
	long count = size;

	if ((unsigned long)address < 0x10000)
		return 0;
	__try
	{
		do
		{
			volatile char byte = *page;
			char* next = (char*)(((unsigned long)page + 0x1000) & ~0xfff);

			count -= next - page;
			page = next;
		}
		while (count > 0);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		ok = 0;
	}
	return ok;
}

VA(0x008dc3e0, 0x18)
int __fastcall _shi_sysValidateFunction(void* function)
{
	if ((unsigned long)function < 0x10000)
		return 0;
	return !IsBadCodePtr((FARPROC)function);
}

/* Makes a shared pool known to this process: one that it has the address of, or one that another process named. */
VA(0x008dc400, 0x201)
t_pool* __fastcall _shi_registerShared(t_pool* pool, char const* name, int registered, int* known)
{
	HANDLE mapping = 0;
	t_shared* shared = 0;

	if (registered)
		return pool;
	if (!pool || !(shared = shi_findSharedPool(pool)))
	{
		if (!name)
		{
			if (!pool)
				return 0;
			__try
			{
				if (!_shi_sysValidatePtr(pool, sizeof(t_pool), 0x102) || pool->magic != POOL_MAGIC || !(pool->flags & POOL_NAMED))
					return 0;
			}
			__except (EXCEPTION_EXECUTE_HANDLER)
			{
				return 0;
			}
		}
		else
		{
			unsigned long reserved;
			void* base;
			char* mapped;

			mapping = OpenFileMappingA(FILE_MAP_ALL_ACCESS, 0, name);
			if (!mapping)
				return 0;
			mapped = MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, SEGMENT_BYTES);
			if (!mapped)
				goto failed;
			reserved = ((t_pool*)(mapped + SEGMENT_HEADER))->reserved;
			base = ((t_pool*)(mapped + SEGMENT_HEADER))->base;
			pool = (t_pool*)(mapped + SEGMENT_HEADER);
			UnmapViewOfFile(mapped);
			shared = shi_findSharedPool(pool);
			if (shared)
			{
				CloseHandle(mapping);
				mapping = shared->mapping;
			}
			else
			{
				mapped = MapViewOfFileEx(mapping, FILE_MAP_ALL_ACCESS, 0, 0, reserved, base);
				if (!mapped)
					goto failed;
				pool = (t_pool*)(mapped + SEGMENT_HEADER);
			}
		}
	}
	if (!shared && !(shared = shi_findSharedPool(pool)))
	{
		shared = shi_insertSharedPool(pool, mapping);
		if (!shared)
			goto failed;
		if (known)
			*known = 0;
	}
	else if (known)
		*known = 1;
	if (!shared->mutex && pool->flags & POOL_LOCKED)
	{
		shared->mutex = OpenMutexA(MUTEX_ALL_ACCESS, 0, pool->owner.mutex_name);
		if (!shared->mutex)
			goto failed;
	}
	return pool;

failed:
	if (pool)
		_shi_unregisterShared(pool, 0);
	if (mapping && !shared)
		CloseHandle(mapping);
	return 0;
}

VA(0x008dc610, 0x8d)
int __fastcall _shi_unregisterShared(t_pool* pool, int unknown)
{
	t_shared* shared = shi_findSharedPool(pool);
	HANDLE mapping = 0;

	if (shared)
	{
		if (shared->mutex)
		{
			ReleaseMutex(shared->mutex);
			CloseHandle(shared->mutex);
		}
		mapping = shared->mapping;
	}
	if (_shi_sysValidatePtr(pool, sizeof(t_pool), 0x102) && pool->magic == POOL_MAGIC)
		_shi_taskRemovePool(pool);
	if (pool->flags & POOL_NAMED)
	{
		if (!(pool->flags & POOL_SHARED))
			VirtualFree(pool->base, pool->reserved, MEM_DECOMMIT);
	}
	else
		UnmapViewOfFile(pool->base);
	if (mapping)
		CloseHandle(mapping);
	return 0;
}

/* Memory for a pool that the processes of the list can all map at the same address. */
VA(0x008dc6a0, 0x224)
t_pool* __fastcall _shi_sysAllocNamedShared(unsigned long size, unsigned long reserve, unsigned long flags, void* address,
	unsigned long processes, unsigned long* process_ids, SECURITY_ATTRIBUTES* security, char const* name)
{
	HANDLE mapping;
	t_shared* shared = 0;
	void* refused = 0;
	void* at;
	char* view;

	if (!name)
		return 0;
	size += SEGMENT_HEADER;
	if (flags & REGION_ONE_PAGE && size > LARGEST_PAGE)
		size = LARGEST_PAGE;
	size = ROUND_TO_SEGMENT(size);
	reserve = max(reserve, SMALLEST_SHARED);
	mapping = OpenFileMappingA(FILE_MAP_ALL_ACCESS, 0, name);
	if (mapping)
	{
		CloseHandle(mapping);
		return 0;
	}
	mapping = CreateFileMappingA(INVALID_HANDLE_VALUE, security, PAGE_READWRITE | SEC_RESERVE, 0, reserve, name);
	if (!mapping)
		return 0;
	at = shi_findSharedAddress(address, reserve, processes, process_ids);
	while (at && at != refused)
	{
		t_pool* pool;

		view = MapViewOfFileEx(mapping, FILE_MAP_ALL_ACCESS, 0, 0, reserve, at);
		if (!view)
			break;
		if (!VirtualAlloc(view, size, MEM_COMMIT, PAGE_READWRITE))
			break;
		if (flags & POOL_VIRTUAL_LOCK)
			VirtualLock(view, size);
		pool = (t_pool*)(view + SEGMENT_HEADER);
		shared = shi_insertSharedPool(pool, mapping);
		if (!shared)
			break;
		if (!shi_initPoolMutexShr(pool, security))
			break;
		if (shi_isNT() && processes && !shi_putSharedPoolMapping(name, pool, processes, process_ids))
		{
			if (shared->mutex)
				CloseHandle(shared->mutex);
			shi_deleteSharedPool(shared);
			memset(&((t_pool*)(view + SEGMENT_HEADER))->next, 0, 16);
			UnmapViewOfFile(view);
			shared = 0;
			refused = view;
			view = 0;
			at = 0;
		}
		if (view)
		{
			shi_initRegion(view, reserve, size);
			return (t_pool*)(view + SEGMENT_HEADER);
		}
		at = shi_findSharedAddress(at, reserve, processes, process_ids);
	}
	if (shared)
	{
		if (shared->mutex)
			CloseHandle(shared->mutex);
		shi_deleteSharedPool(shared);
	}
	if (view)
		UnmapViewOfFile(view);
	CloseHandle(mapping);
	return 0;
}

/* The same record for a pool in memory that the program itself shares. */
VA(0x008dc8d0, 0x50)
int shi_registerRegion(t_pool* pool, unsigned long flags, SECURITY_ATTRIBUTES* security)
{
	t_shared* shared = shi_insertSharedPool(pool, 0);

	if (!shared)
		return 0;
	if (flags & POOL_LOCKED && !shi_initPoolMutexShr(pool, security))
	{
		if (shared->mutex)
			CloseHandle(shared->mutex);
		shi_deleteSharedPool(shared);
		return 0;
	}
	return 1;
}

/* An address where all processes have `size` bytes free. Without a wish the search starts at a random one. */
VA(0x008dc920, 0x1cb)
void* __fastcall shi_findSharedAddress(void* address, unsigned long size, unsigned long processes,
	unsigned long* process_ids)
{
	void* found = 0;
	HANDLE* handles;
	unsigned long last;
	unsigned long i;
	char* top;
	char* bottom;
	char* start;
	char* at;

	if (!shi_isNT())
		processes = 0;
	processes++;
	handles = _shi_sysAllocNear(processes * sizeof(HANDLE));
	if (!handles)
		return 0;
	handles[0] = GetCurrentProcess();
	last = i = processes - 1;
	for (; i; i--)
	{
		handles[i] = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, 0, process_ids[i - 1]);
		if (!handles[i])
			goto done;
	}
	if (shi_isNT())
	{
		SYSTEM_INFO info;

		GetSystemInfo(&info);
		top = info.lpMaximumApplicationAddress;
		bottom = info.lpMinimumApplicationAddress;
	}
	else
	{
		bottom = (char*)0x80000000;
		top = (char*)0xbfffffff;
	}
	if (!address)
		address = bottom + (top - bottom) / 2 + (unsigned long)(rand() * rand()) % ((top - bottom) / 2);
	at = start = (char*)((unsigned long)address & SEGMENT_MASK);
	do
	{
		HANDLE* handle = handles;
		long length = top - at;
		unsigned long count = processes;
		char* result;
		unsigned long free_length;

		do
		{
			result = shi_findAddrInProcess(*handle++, at, size, top, &free_length);
			if (result)
			{
				length += at - result;
				at = result;
				length = min(length, (long)free_length);
			}
		}
		while (result && length >= (long)size && --count);
		if (result && length >= (long)size)
			found = result;
		at += length;
		if (at >= top && start != bottom)
		{
			top = start;
			start = bottom;
			at = bottom;
		}
	}
	while (!found && at < top);
done:
	for (i = last; i && handles[i]; i--)
		CloseHandle(handles[i]);
	_shi_sysFreeNear(handles);
	return found;
}

VA(0x008dcaf0, 0x73)
void* __fastcall shi_findAddrInProcess(HANDLE process, char* at, unsigned long size, char* end, unsigned long* length)
{
	MEMORY_BASIC_INFORMATION info;

	while (at < end)
	{
		VirtualQueryEx(process, at, &info, sizeof info);
		if (info.State == MEM_FREE && info.RegionSize >= size)
		{
			*length = info.RegionSize;
			return at;
		}
		at += ROUND_TO_SEGMENT(info.RegionSize);
	}
	return 0;
}

VA(0x008dcb70, 0x8)
int __fastcall shi_putSharedPoolMapping(char const* name, t_pool* pool, unsigned long processes,
	unsigned long* process_ids)
{
	return 1;
}

VA(0x008dcb80, 0x9)
t_pool** __fastcall _shi_getNextPool(t_pool* pool)
{
	return &shi_findSharedPool(pool)->next_pool;
}

VA(0x008dcb90, 0x11)
void __fastcall shi_delNextPool(t_pool* pool)
{
	t_shared* shared = shi_findSharedPool(pool);

	if (shared)
		shi_deleteSharedPool(shared);
}

/* The first shared pool brings the mutex that guards moveable blocks among the processes. */
VA(0x008dcbb0, 0x109)
t_shared* __fastcall shi_insertSharedPool(t_pool* pool, HANDLE mapping)
{
	t_shared* shared = _shi_sysAllocNear(sizeof(t_shared));

	if (!shared)
	{
		_shi_invokeErrorHandler1(pool, ERROR_OUT_OF_MEMORY);
		return 0;
	}
	shared->pool = pool;
	shared->mapping = mapping;
	shared->mutex = 0;
	shared->next_pool = 0;
	if (shi_sharedPools)
	{
		shared->previous = shi_sharedPools;
		shared->next = shi_sharedPools->next;
		shi_sharedPools->next->previous = shared;
		shi_sharedPools->next = shared;
	}
	else
	{
		int initialized = 0;

		LOCK_MOVEABLE(0);
		shi_createAndEnterMutexShr(&_shi_mutexMov, shi_mutexMovName, &initialized);
		UNLOCK_MOVEABLE();
		shared->next = shared->previous = shared;
		shi_sharedPools = shared;
	}
	return shared;
}

VA(0x008dccc0, 0xbe)
void __fastcall shi_deleteSharedPool(t_shared* shared)
{
	if (shared == shi_sharedPools)
	{
		if (shared == shared->next)
		{
			LOCK_MOVEABLE(;);
			ReleaseMutex(_shi_mutexMov);
			CloseHandle(_shi_mutexMov);
			_shi_mutexMov = 0;
			UNLOCK_MOVEABLE();
			shi_sharedPools = 0;
		}
		else
			shi_sharedPools = shared->next;
	}
	shared->previous->next = shared->next;
	shared->next->previous = shared->previous;
	_shi_sysFreeNear(shared);
}

VA(0x008dcd80, 0x1f)
t_shared* __fastcall shi_findSharedPool(t_pool* pool)
{
	t_shared* shared = shi_sharedPools;

	if (shared)
		do
		{
			if (shared->pool == pool)
				return shared;
			shared = shared->next;
		}
		while (shared != shi_sharedPools);
	return 0;
}

/* Dropped: nothing in the program calls it. */
unsigned long __fastcall _shi_getCurrentProcessID(void)
{
	return GetCurrentProcessId();
}

VA(0x008dcda0, 0x35)
int __fastcall shi_createAndEnterMutexShr(HANDLE* mutex, char const* name, int* initialized)
{
	if (!*initialized)
	{
		*mutex = CreateMutexA(0, 0, name);
		*initialized = 1;
	}
	WaitForSingleObject(*mutex, INFINITE);
	return 1;
}

VA(0x008dcde0, 0x84)
int __fastcall shi_initPoolMutexShr(t_pool* pool, SECURITY_ATTRIBUTES* security)
{
	t_shared* shared = shi_findSharedPool(pool);

	if (shared && !shared->mutex)
	{
		char* name = pool->owner.mutex_name;

		do
		{
			shi_genMutexName(pool, name);
			shared->mutex = CreateMutexA(security, 0, name);
			if (shared->mutex)
				return 1;
		}
		while (GetLastError() == ERROR_ALREADY_EXISTS);
	}
	return shared && shared->mutex;
}

VA(0x008dce70, 0x38)
void __fastcall shi_genMutexName(t_pool* pool, char* name)
{
	srand(GetCurrentThreadId() ^ (unsigned long)pool);
	sprintf(name, "SHI%lX", rand() * rand());
}

VA(0x008dceb0, 0x14)
void __fastcall shi_termPoolMutexShr(t_pool* pool)
{
	t_shared* shared = shi_findSharedPool(pool);

	if (shared)
		CloseHandle(shared->mutex);
}

VA(0x008dced0, 0x23)
int __fastcall shi_enterPoolMutexShr(t_pool* pool)
{
	t_shared* shared = shi_findSharedPool(pool);

	if (shared)
		return WaitForSingleObject(shared->mutex, INFINITE) != WAIT_FAILED;
	return 0;
}

VA(0x008dcf00, 0x14)
void __fastcall shi_leavePoolMutexShr(t_pool* pool)
{
	t_shared* shared = shi_findSharedPool(pool);

	if (shared)
		ReleaseMutex(shared->mutex);
}

/* The lock of the default pool lives only while the pool is set up. */
VA(0x008dcf20, 0x1c)
int __stdcall _shi_enterCriticalSection(void)
{
	InitializeCriticalSection(&_shi_mutexDefpool);
	EnterCriticalSection(&_shi_mutexDefpool);
	return 1;
}

VA(0x008dcf40, 0x17)
void __stdcall _shi_leaveCriticalSection(void)
{
	LeaveCriticalSection(&_shi_mutexDefpool);
	DeleteCriticalSection(&_shi_mutexDefpool);
}

VA(0x008dcf60, 0x2b)
int __cdecl _shi_createAndEnterMutex(CRITICAL_SECTION* mutex, int* initialized)
{
	if (!*initialized)
	{
		InitializeCriticalSection(mutex);
		*initialized = 1;
	}
	EnterCriticalSection(mutex);
	return 1;
}

/* Takes the lock of a pool that may be gone meanwhile. */
VA(0x008dcf90, 0xe6)
int __cdecl shi_enterPoolMutexSafely(t_pool* pool)
{
	__try
	{
		LOCK_POOL(pool, 0);
		if (_shi_sysValidatePtr(pool, sizeof(t_pool), 0x102) && pool->magic == POOL_MAGIC)
			return 1;
		UNLOCK_POOL(pool);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
	}
	return 0;
}

/* Many threads may start pools at once, as long as none ends one. */
VA(0x008dd080, 0x82)
int __cdecl shi_enterPoolInitMutexReader(void)
{
	int entered = 1;

	if (!LOCK_GLOBAL())
		return 0;
	if (shi_initPoolReaders == -1)
	{
		InitializeCriticalSection(&shi_mutexPoolReaders);
		shi_initPoolReaders = 0;
	}
	UNLOCK_GLOBAL();
	EnterCriticalSection(&shi_mutexPoolReaders);
	if (!shi_initPoolReaders++ && !shi_enterPoolInitMutexWriter(0))
		entered = 0;
	LeaveCriticalSection(&shi_mutexPoolReaders);
	return entered;
}

VA(0x008dd110, 0x29)
void __cdecl shi_leavePoolInitMutexReader(void)
{
	EnterCriticalSection(&shi_mutexPoolReaders);
	if (!--shi_initPoolReaders)
		shi_leavePoolInitMutexWriter();
	LeaveCriticalSection(&shi_mutexPoolReaders);
}

/* -1 if it takes too long: then the pool waits in a list, and is freed later. */
VA(0x008dd140, 0xc5)
int __cdecl shi_enterPoolInitMutexWriter(t_pool* pool)
{
	int entered = 1;
	unsigned long timeout = pool && !(pool->flags & POOL_NAMED) ? 1000 : INFINITE;

	if (!LOCK_GLOBAL())
		return 0;
	if (!shi_mutexPoolInit)
	{
		shi_mutexPoolInit = CreateEventA(0, 0, 1, 0);
		if (!shi_mutexPoolInit)
			entered = 0;
	}
	UNLOCK_GLOBAL();
	if (entered && WaitForSingleObject(shi_mutexPoolInit, timeout) == WAIT_TIMEOUT && pool)
	{
		if (!LOCK_GLOBAL())
			return 0;
		pool->next_to_free = shi_poolsToFree;
		shi_poolsToFree = pool;
		UNLOCK_GLOBAL();
		entered = -1;
	}
	return entered;
}

VA(0x008dd210, 0xd)
void __cdecl shi_leavePoolInitMutexWriter(void)
{
	SetEvent(shi_mutexPoolInit);
}

/* Dropped here: _shi_closePoolInitMutex, a name of ours. */

VA(0x008dd220, 0x6)
unsigned long __fastcall _shi_getCurrentThreadID(void)
{
	return GetCurrentThreadId();
}

/*
 * Dropped: nothing in the programs calls it. The name is ours. The DLLs of 6.02 have it in this place, and in the campaign editor
 * LINK met Sleep behind the names of this file and in front of MFC's.
 *
 * The game's library has it, too. There the game itself names Sleep first, and the tables of the game's forced link
 * (config/exact/fold.tsv) are written for an object without this function: take the condition away when they are written again.
 */
#ifdef SHI_MFC
void __fastcall shi_sysYield(void)
{
	Sleep(0);
}
#endif

VA(0x008dd230, 0x1e)
int __cdecl shi_isNT(void)
{
	DATA_AT(0x00ad3108)
	static unsigned long version = 0;

	if (!version)
		version = GetVersion();
	return version < 0x80000000;
}
