// A rectangle on the screen, in pixels. The right and the bottom edge lie outside.
#ifndef SCREEN_RECT_H
#define SCREEN_RECT_H

#include "screen_point.h"

struct t_screen_rect
{
	t_screen_rect()
		: left(0), top(0), right(0), bottom(0)
	{
	}
	t_screen_rect(int new_left, int new_top, int new_right, int new_bottom)
		: left(new_left), top(new_top), right(new_right), bottom(new_bottom)
	{
	}
	t_screen_rect(t_screen_point const& top_left, t_screen_point const& bottom_right)
		: left(top_left.x), top(top_left.y), right(bottom_right.x), bottom(bottom_right.y)
	{
	}

	int width() const
	{
		return right - left;
	}
	int height() const
	{
		return bottom - top;
	}
	t_screen_point size() const
	{
		return t_screen_point(width(), height());
	}
	t_screen_point top_left() const
	{
		return t_screen_point(left, top);
	}
	t_screen_point top_right() const
	{
		return t_screen_point(right, top);
	}
	t_screen_point bottom_left() const
	{
		return t_screen_point(left, bottom);
	}
	t_screen_point bottom_right() const
	{
		return t_screen_point(right, bottom);
	}

	t_screen_rect& operator+=(t_screen_point const& offset)
	{
		left += offset.x;
		top += offset.y;
		right += offset.x;
		bottom += offset.y;
		return *this;
	}
	t_screen_rect& operator-=(t_screen_point const& offset)
	{
		left -= offset.x;
		top -= offset.y;
		right -= offset.x;
		bottom -= offset.y;
		return *this;
	}
	t_screen_rect& operator<<=(int shift)
	{
		left <<= shift;
		top <<= shift;
		right <<= shift;
		bottom <<= shift;
		return *this;
	}
	t_screen_rect& operator>>=(int shift)
	{
		left >>= shift;
		top >>= shift;
		right >>= shift;
		bottom >>= shift;
		return *this;
	}

	int left;
	int top;
	int right;
	int bottom;
};

inline bool operator==(t_screen_rect const& left, t_screen_rect const& right)
{
	return left.left == right.left && left.top == right.top && left.right == right.right
	    && left.bottom == right.bottom;
}

inline bool operator!=(t_screen_rect const& left, t_screen_rect const& right)
{
	return !(left == right);
}

inline t_screen_rect operator+(t_screen_rect const& rect, t_screen_point const& offset)
{
	t_screen_rect result = rect;

	result += offset;
	return result;
}

inline t_screen_rect operator+(t_screen_point const& offset, t_screen_rect const& rect)
{
	return rect + offset;
}

inline t_screen_rect operator-(t_screen_rect const& rect, t_screen_point const& offset)
{
	t_screen_rect result = rect;

	result -= offset;
	return result;
}

inline t_screen_rect operator<<(t_screen_rect const& rect, int shift)
{
	t_screen_rect result = rect;

	result <<= shift;
	return result;
}

inline t_screen_rect operator>>(t_screen_rect const& rect, int shift)
{
	t_screen_rect result = rect;

	result >>= shift;
	return result;
}

#endif
