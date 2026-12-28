// The part of Microsoft's HTML Help that the campaign editor calls itself.
//
// Evidence: written from the program and from Microsoft's public documentation of the function,
// since the toolchain has no htmlhelp.h of HTML Help Workshop. The editor calls it with no window,
// the command 0 and no data, and it returns after four parameters of its own.
#ifndef HTMLHELP_H
#define HTMLHELP_H

#define HH_DISPLAY_TOPIC 0x0000

extern "C" HWND WINAPI HtmlHelpA(HWND caller, LPCSTR file, UINT command, DWORD data);

#define HtmlHelp HtmlHelpA

#endif
