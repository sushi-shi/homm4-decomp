/* The handler that Visual C++'s _set_new_handler sets. */
#include <new.h>

#include "shi.h"

/* The C library's variable for the handler. Nothing in the program reads it: the C library's own object has another one. */
DATA_AT(0x00ad3120)
_PNH _pnhHeap = 0;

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
