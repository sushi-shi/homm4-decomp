/* The part of htmlhelp.lib linked into the editor. It calls the installed HTML Help control. */
#include <windows.h>
#include <htmlhelp.h>

typedef HWND (WINAPI* t_html_help)(HWND, LPCSTR, UINT, DWORD);
typedef HWND (WINAPI* t_html_help_wide)(HWND, LPCWSTR, UINT, DWORD);

static const char k_library_name[] = "hhctrl.ocx";
static const char k_control_key[] = "CLSID\\{ADB880A6-D8FF-11CF-9377-00AA003B7A11}\\InprocServer32";

extern "C" HWND WINAPI HtmlHelpW(HWND caller, LPCWSTR file, UINT command, DWORD data);

static BOOL WINAPI get_control_path(char* path);

HWND WINAPI HtmlHelpA(HWND caller, LPCSTR file, UINT command, DWORD data)
{
	static HMODULE control;
	static BOOL    tried;
	static t_html_help html_help;

	if (!control && !tried)
	{
		char path[MAX_PATH];

		if (get_control_path(path))
			control = LoadLibraryA(path);
		if (!control)
		{
			control = LoadLibraryA(k_library_name);
			if (!control)
				goto failed;
		}
	}
	if (!html_help)
	{
		html_help = reinterpret_cast<t_html_help>(GetProcAddress(control, MAKEINTRESOURCE(14)));
		if (!html_help)
			goto failed;
	}
	return html_help(caller, file, command, data);

failed:
	tried = TRUE;
	return NULL;
}

/* Dropped: LINK left this function out, but its three variables stand between those of HtmlHelpA. The names of the six are ours: the
   compiler orders them by a hash of the name, and these have the order of the program. */
HWND WINAPI HtmlHelpW(HWND caller, LPCWSTR file, UINT command, DWORD data)
{
	static HMODULE control;
	static BOOL    tried;
	static t_html_help_wide html_help;

	if (!control && !tried)
	{
		char path[MAX_PATH];

		if (get_control_path(path))
			control = LoadLibraryA(path);
		if (!control)
		{
			control = LoadLibraryA(k_library_name);
			if (!control)
				goto failed;
		}
	}
	if (!html_help)
	{
		html_help = reinterpret_cast<t_html_help_wide>(GetProcAddress(control, MAKEINTRESOURCE(15)));
		if (!html_help)
			goto failed;
	}
	return html_help(caller, file, command, data);

failed:
	tried = TRUE;
	return NULL;
}

static BOOL WINAPI get_control_path(char* path)
{
	HKEY key;
	BOOL found = FALSE;

	if (RegOpenKeyExA(HKEY_CLASSES_ROOT, k_control_key, 0, KEY_READ, &key) == ERROR_SUCCESS)
	{
		DWORD size = MAX_PATH;

		if (RegQueryValueExA(key, "", NULL, NULL, reinterpret_cast<BYTE*>(path), &size) == ERROR_SUCCESS)
			found = TRUE;
		RegCloseKey(key);
		return found;
	}
	return FALSE;
}
