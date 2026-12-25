// The part of SmartHeap 6.01, the memory manager that the game is linked with,
// that the game calls itself.
//
// Evidence: written from the program, since the vendor's headers may not be passed on
// (vendor/README.md). The names, the calling convention and what the functions return agree with
// the header of SmartHeap 5.0, the closest version that was published. There MEM_POOL is a pointer
// to a structure; the game only hands it on.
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
