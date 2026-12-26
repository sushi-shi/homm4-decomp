/* operator new and delete. */
#include "va.h"

#include "shi.h"

VA(0x008d98a0, 0x12)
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
