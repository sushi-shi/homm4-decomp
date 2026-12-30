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
	t_screen_rect(t_screen_point const& top_left, t_screen_point const& size)
		: left(top_left.x), top(top_left.y), right(top_left.x + size.x), bottom(top_left.y + size.y)
	{
	}

	bool contains(t_screen_rect const& other) const
	{
		return left <= other.left && right >= other.right && top <= other.top && bottom >= other.bottom;
	}
	int height() const
	{
		return bottom - top;
	}
	int width() const
	{
		return right - left;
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
		right += offset.x;
		top += offset.y;
		bottom += offset.y;
		return *this;
	}
	t_screen_rect& operator-=(t_screen_point const& offset)
	{
		left -= offset.x;
		right -= offset.x;
		top -= offset.y;
		bottom -= offset.y;
		return *this;
	}
	t_screen_rect& operator<<=(int shift)
	{
		left <<= shift;
		right <<= shift;
		top <<= shift;
		bottom <<= shift;
		return *this;
	}
	t_screen_rect& operator>>=(int shift)
	{
		left >>= shift;
		right >>= shift;
		top >>= shift;
		bottom >>= shift;
		return *this;
	}
#ifdef __AFXWIN_H__

	// Only the windows of the campaign editor use it.
	//
	// Evidence: this and the editor's free to_windows_rect have the same instructions and
	// calling sequence at 0x41ec90. The inliner distinguishes them in select_object.
	operator RECT() const
	{
		RECT result = {left, top, right, bottom};

		return result;
	}
#endif

	int left;
	int top;
	int right;
	int bottom;
}; // SIZE(t_screen_rect, 0x10)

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
	t_screen_rect result(rect);

	result += offset;
	return result;
}

inline t_screen_rect operator+(t_screen_point const& offset, t_screen_rect const& rect)
{
	return rect + offset;
}

inline t_screen_rect operator-(t_screen_rect const& rect, t_screen_point const& offset)
{
	t_screen_rect result(rect);

	result -= offset;
	return result;
}

inline t_screen_rect operator<<(t_screen_rect const& rect, int shift)
{
	t_screen_rect result(rect);

	result <<= shift;
	return result;
}

inline t_screen_rect operator>>(t_screen_rect const& rect, int shift)
{
	t_screen_rect result(rect);

	result >>= shift;
	return result;
}

inline bool is_normalized(t_screen_rect const& rect)
{
	return rect.left <= rect.right && rect.top <= rect.bottom;
}

inline bool is_point_in_rect(t_screen_point const& point, t_screen_rect const& rect)
{
	return point.x >= rect.left && point.x < rect.right && point.y >= rect.top && point.y < rect.bottom;
}

inline bool intersect(t_screen_rect const& left, t_screen_rect const& right)
{
	return left.left < right.right && right.left < left.right && left.top < right.bottom
	    && right.top < left.bottom;
}

inline t_screen_rect intersection(t_screen_rect const& left, t_screen_rect const& right)
{
	return t_screen_rect(left.left > right.left ? left.left : right.left,
	                     left.top > right.top ? left.top : right.top,
	                     left.right < right.right ? left.right : right.right,
	                     left.bottom < right.bottom ? left.bottom : right.bottom);
}

// The smallest rectangle around both.
inline t_screen_rect get_extent(t_screen_rect const& left, t_screen_rect const& right)
{
	return t_screen_rect(left.left < right.left ? left.left : right.left,
	                     left.top < right.top ? left.top : right.top,
	                     left.right > right.right ? left.right : right.right,
	                     left.bottom > right.bottom ? left.bottom : right.bottom);
}

#endif
