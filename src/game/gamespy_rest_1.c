/*
 * PLACEHOLDER (docs/cleanup/levers.md): four C files of GameSpy's library are missing, of which the program keeps nothing but the
 * rest of the .bss. The Rich header counts them, the imports and the order of the runtime's objects show what they named.
 *
 * - strncpy, _strdup, tolower and strchr: proven. Their objects stand in this order in front of clock's, and nobody else
 *   named them earlier.
 * - send, recv and WSAGetLastError: met and dropped by the original's LINK; only their number is known, the names are chosen.
 * - strdup, the old name of _strdup, and qsort: the Rich header counts one alias of OLDNAMES.LIB and one object of the runtime more
 *   than all others need, and the object left nothing in the program. Both names are chosen; the published darray.c calls qsort.
 * - 1,820 bytes: what the two other files leave of the 2,876 between windows_game and SmartHeap. That one file has them is chosen.
 */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static char g_rest[1820];

/* The object lists the names in reverse. */
void name_rest_imports(void)
{
	WSAGetLastError();
	recv(0, 0, 0, 0);
	send(0, 0, 0, 0);
	strdup(0);
	qsort(0, 0, 0, 0);
	strchr(0, 0);
	tolower(0);
	_strdup(0);
	strncpy(g_rest, 0, 2);
}
