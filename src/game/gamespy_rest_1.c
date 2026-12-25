/*
 * A placeholder: four C files of GameSpy's library are missing, of which the program keeps nothing but the rest of the .bss.
 */
#include <ctype.h>
#include <string.h>
#include <windows.h>

static char g_rest[1820];

/* The object lists the names in reverse. */
void name_rest_imports(void)
{
	WSAGetLastError();
	recv(0, 0, 0, 0);
	send(0, 0, 0, 0);
	strlwr(0);
	strchr(0, 0);
	tolower(0);
	_strdup(0);
	strncpy(g_rest, 0, 2);
}
