/*
 * PLACEHOLDER (docs/cleanup/levers.md): four C files of GameSpy's library are missing, of which the program keeps nothing but the
 * rest of the .bss. The Rich header counts them, the imports and the order of the runtime's objects show what they named.
 *
 * - strncpy, _strdup, tolower and strchr: proven. Their objects stand in this order in front of clock's, and nobody else
 *   named them earlier.
 * - send, recv and __WSAFDIsSet: met and dropped by the original's LINK; only their number is known. The names are chosen: the
 *   published gserverlist.c calls all three (docs/reference/linked-objects.md).
 * - strdup, the old name of _strdup, and qsort: the Rich header counts one alias of OLDNAMES.LIB and one object of the runtime more
 *   than all others need, and the object left nothing in the program. Both names are chosen; the published darray.c calls qsort.
 * - 1,824 bytes, or up to three fewer: what the two other files leave of the 2,876 between windows_game and SmartHeap. That one file
 *   has them is chosen.
 *
 * The names stand in directives for the linker and not in a function, because a function of ours would have a part in the choice
 * among equal functions (docs/reference/linked-objects.md). The linker looks for them in this order and drops what nobody uses.
 */
#pragma comment(linker, "/include:_strncpy")
#pragma comment(linker, "/include:__strdup")
#pragma comment(linker, "/include:_tolower")
#pragma comment(linker, "/include:_strchr")
#pragma comment(linker, "/include:_qsort")
#pragma comment(linker, "/include:_strdup")
#pragma comment(linker, "/include:_send@16")
#pragma comment(linker, "/include:_recv@16")
#pragma comment(linker, "/include:___WSAFDIsSet@8")

char g_rest[1824] = {0};
