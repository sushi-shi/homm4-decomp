// What the game calls of SmartHeap, on top of the C runtime's own memory.
//
// The original is linked with SmartHeap 6.01, which also replaces malloc and new. It is not free,
// so the usual build does without it. The game itself asks SmartHeap only how much memory is in use,
// for a small window that shows it, and to give back what is free.
#include <malloc.h>
#include <smrtheap.h>
#include <windows.h>

MEM_POOL MemDefaultPool;

MEM_POOL __stdcall MemInitDefaultPool()
{
	MemDefaultPool = GetProcessHeap();
	return MemDefaultPool;
}

// Gives free pages back to Windows. The result is the size that is left; the game does not look at it.
unsigned long __stdcall MemPoolShrink(MEM_POOL pool)
{
	_heapmin();
	return MemPoolSize(pool);
}

// The memory that the C runtime has given out.
unsigned long __stdcall MemPoolSize(MEM_POOL pool)
{
	unsigned long total = 0;
	_HEAPINFO     entry;

	entry._pentry = 0;
	while (_heapwalk(&entry) == _HEAPOK)
	{
		if (entry._useflag == _USEDENTRY)
			total += entry._size;
	}
	return total;
}
