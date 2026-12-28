/* What operator new calls. The maker's name of this file is not known. */
#include "shi.h"

#ifdef SHI_MFC
void __stdcall AfxThrowMemoryException();
#endif

typedef void (__cdecl* t_new_handler)(void);

DATA_AT(0x00ad30cc)
t_new_handler _new_handler = 0;

/* Tries again as long as a handler finds memory: the one of Visual C++, else the one of the C++ standard. */
VA(0x008dbf00, 0x6e)
void* __cdecl shi_New(unsigned long size, unsigned int flags, t_pool* pool)
{
	void* block;

	if (!size)
		size = 1;
	if (MemDefaultPoolFlags & POOL_ZERO)
		flags |= BLOCK_ZERO;
	if (!MemDefaultPool)
		MemInitDefaultPool();
	for (;;)
	{
		if ((pool || (pool = MemDefaultPool)) && (block = MemAllocPtr(pool, size, flags)))
			return block;
		if (!shi_call_new_handler_msc(size, 0))
		{
			if (_new_handler)
				_new_handler();
			else
			{
#ifdef SHI_MFC
				AfxThrowMemoryException();
#endif
				return 0;
			}
		}
	}
}
