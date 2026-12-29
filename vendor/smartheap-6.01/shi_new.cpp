/*
 * What operator new calls. The maker's name of this file is not known.
 *
 * With SHI_MFC it is the object of a library for programs with MFC, which LINK searches in front of haw32m.lib: it throws MFC's
 * exception, and MFC's two handlers and the mark of the linker for operator new stand beside it.
 */
#ifdef SHI_MFC
#include <afxwin.h>
#include <afxstat_.h>
#endif

#include "shi.h"

typedef void (__cdecl* t_new_handler)(void);

#ifdef SHI_MFC
/* The program's own files name it as they name SmartHeap_malloc. The name is ours. */
extern "C" int SmartHeap_new = 1;
#endif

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

#ifdef SHI_MFC
int AFX_CDECL AfxNewHandler(size_t)
{
	AfxThrowMemoryException();
	return 0;
}

_PNH AFXAPI AfxSetNewHandler(_PNH handler)
{
	AFX_MODULE_THREAD_STATE* state = AfxGetModuleThreadState();
	_PNH previous = state->m_pfnNewHandler;

	state->m_pfnNewHandler = handler;
	return previous;
}
#endif
