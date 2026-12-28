/* The part of htmlhelp.lib linked into the editor. It calls the installed HTML Help control. */
#include <windows.h>
#include <htmlhelp.h>

typedef HWND (WINAPI* t_html_help)(HWND, LPCSTR, UINT, DWORD);

static HMODULE     g_control;
static BOOL        g_failed;
static t_html_help g_html_help;

static BOOL WINAPI get_control_path(char* path);

HWND WINAPI HtmlHelpA(HWND caller, LPCSTR file, UINT command, DWORD data)
{
	if (!g_control && !g_failed)
	{
		char path[MAX_PATH];

		if (get_control_path(path))
			g_control = LoadLibraryA(path);
		if (!g_control)
		{
			g_control = LoadLibraryA("hhctrl.ocx");
			if (!g_control)
				goto failed;
		}
	}
	if (!g_html_help)
	{
		g_html_help = reinterpret_cast<t_html_help>(GetProcAddress(g_control, MAKEINTRESOURCE(14)));
		if (!g_html_help)
			goto failed;
	}
	return g_html_help(caller, file, command, data);

failed:
	g_failed = TRUE;
	return NULL;
}

static BOOL WINAPI get_control_path(char* path)
{
	HKEY key;
	BOOL found = FALSE;

	if (RegOpenKeyExA(HKEY_CLASSES_ROOT, "CLSID\\{ADB880A6-D8FF-11CF-9377-00AA003B7A11}\\InprocServer32",
	                  0, KEY_READ, &key) == ERROR_SUCCESS)
	{
		DWORD size = MAX_PATH;

		if (RegQueryValueExA(key, "", NULL, NULL, reinterpret_cast<BYTE*>(path), &size) == ERROR_SUCCESS)
			found = TRUE;
		RegCloseKey(key);
		return found;
	}
	return FALSE;
}
