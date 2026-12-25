// The part of SmartHeap 6.01, the memory manager that the game is linked with,
// that the game calls itself.
#ifndef SMRTHEAP_H
#define SMRTHEAP_H

typedef void* MEM_POOL;

extern "C"
{
	extern MEM_POOL MemDefaultPool;

	MEM_POOL __stdcall MemInitDefaultPool();
	unsigned long __stdcall MemPoolShrink(MEM_POOL pool);
	unsigned long __stdcall MemPoolSize(MEM_POOL pool);
}

#endif
