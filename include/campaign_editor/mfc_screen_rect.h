// Between the rectangles of the game's sources and those of Windows.
#ifndef MFC_SCREEN_RECT_H
#define MFC_SCREEN_RECT_H

#include "screen_rect.h"

inline RECT to_windows_rect(t_screen_rect const& rect)
{
	RECT result = {rect.left, rect.top, rect.right, rect.bottom};

	return result;
}

inline t_screen_rect to_screen_rect(RECT const& rect)
{
	return t_screen_rect(rect.left, rect.top, rect.right, rect.bottom);
}

#endif
