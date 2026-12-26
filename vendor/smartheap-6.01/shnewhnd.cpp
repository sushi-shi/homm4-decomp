/* The handler that Visual C++'s _set_new_handler sets. */
#include "va.h"

#include <new.h>

#include "shi.h"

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
