// Rectangles as Windows has them.
#ifndef WINDOWS_RECT_H
#define WINDOWS_RECT_H

#include "screen_rect.h"

#include <windows.h>

inline t_screen_rect from_windows_rect(RECT const& rect)
{
	return t_screen_rect(rect.left, rect.top, rect.right, rect.bottom);
}

inline RECT to_windows_rect(t_screen_rect const& rect)
{
	RECT result;

	result.left = rect.left;
	result.top = rect.top;
	result.right = rect.right;
	result.bottom = rect.bottom;
	return result;
}

#endif
