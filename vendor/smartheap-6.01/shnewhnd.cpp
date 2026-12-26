/* The handler that Visual C++'s _set_new_handler sets. */
#include <new.h>

#include "shi.h"

/* Never read: the variable of Visual C++ 4's C library had this name. That of Visual C++ 6 is another one, with a name of C++. */
extern "C"
{
	DATA_AT(0x00ad3120)
	_PNH _pnhHeap = 0;
}

/* Whether the handler found memory, so that another try is worth it. */
VA(0x008df1a0, 0x31)
int __cdecl shi_call_new_handler_msc(size_t size, int from_malloc)
{
	_PNH handler;

	if (from_malloc && !_query_new_mode())
		return 0;
	handler = _query_new_handler();
	if (handler && handler(size))
		return 1;
	return 0;
}
