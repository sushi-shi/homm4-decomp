/*
 * The data of the third file of GameSpy's library: one number that nobody reads. See gamespy_query.c, also for the placeholder:
 * the buffer and the function.
 */
#include <time.h>
#include <windows.h>

int g_platform_value = 1;

static char g_platform_buffer[260];

void name_platform_imports(void)
{
	LARGE_INTEGER count;

	GetTickCount();
	WSAStartup(0, (WSADATA*)g_platform_buffer);
	WSACleanup();
	ioctlsocket(0, 0, 0);
	setsockopt(0, 0, 0, 0, 0);
	clock();
	QueryPerformanceCounter(&count);
}
