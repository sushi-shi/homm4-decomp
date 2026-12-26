/* The message box that reports an error. */
#include <windows.h>
#include <stdlib.h>

#include "shi.h"

#pragma comment(lib, "user32.lib")

DATA_AT(0x00999680)
static char const szLibName[] = "SmartHeap Library";

/* Whether the user wants another try, which the box offers with `can_retry`. */
VA(0x008df720, 0x84)
int __fastcall _shi_sysReportError(char const* text, int can_retry, t_task* task, t_error* error)
{
	unsigned int style = MB_ICONHAND | MB_TASKMODAL | MB_DEFBUTTON2 | (can_retry ? MB_ABORTRETRYIGNORE : MB_OKCANCEL);

	MessageBeep(0);
	for (;;)
	{
		switch (MessageBoxA(0, text, szLibName, style))
		{
		case IDABORT:
		case IDCANCEL:
			abort();
			return 0;
		case IDRETRY:
			return 1;
		case IDOK:
		case IDIGNORE:
			return 0;
		}
		if (!(style & MB_TASKMODAL))
			return 0;
		style = (style & ~MB_TASKMODAL) | MB_SYSTEMMODAL | MB_ICONHAND;
	}
}
