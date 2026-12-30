// The part of Microsoft's HTML Help that the campaign editor calls itself.
#ifndef HTMLHELP_H
#define HTMLHELP_H

#define HH_DISPLAY_TOPIC 0x0000

extern "C" HWND WINAPI HtmlHelpA(HWND caller, LPCSTR file, UINT command, DWORD data);

#define HtmlHelp HtmlHelpA

#endif
