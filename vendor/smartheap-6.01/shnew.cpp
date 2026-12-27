/* operator new and delete. */
#include "shi.h"

void* __cdecl operator new(size_t size)
{
	return shi_New(size, 0, 0);
}

/* The linker folded it into `free`, which is the same code. */
void __cdecl operator delete(void* block)
{
	if (block)
		MemFreePtr(block);
}
