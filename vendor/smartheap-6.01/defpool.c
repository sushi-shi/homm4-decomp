/* The pool that `malloc` and operator new use. */
#include "shi.h"

DATA_AT(0x00ad3098)
t_pool* MemDefaultPool = 0;

DATA_AT(0x00a88f78)
char shi_copyright[] = "Copyright (C) 1991-1999 Compuware Corporation.  All Rights Reserved.";

VA(0x008d98c0, 0x6c)
t_pool* __stdcall MemInitDefaultPool(void)
{
	if (!_shi_enterCriticalSection())
		return 0;
	if (!MemDefaultPool)
	{
		shi_notSMP();
		SmartHeap_malloc = 1;
		if ((MemDefaultPool = MemPoolInit(MemDefaultPoolFlags)))
		{
			if (MemDefaultPoolPageSize)
				MemPoolSetPageSize(MemDefaultPool, MemDefaultPoolPageSize);
			if (MemDefaultPoolBlockSizeFS != 0xffff)
				MemPoolSetBlockSizeFS(MemDefaultPool, MemDefaultPoolBlockSizeFS);
		}
	}
	_shi_leaveCriticalSection();
	return MemDefaultPool;
}

/* Dropped here: MemFreeDefaultPool. */
