// Binary reading and writing of places on the screen: x and y as two integers.
#ifndef STREAMBUF_SCREEN_POINT_H
#define STREAMBUF_SCREEN_POINT_H

#include "screen_point.h"
#include "streambuf_operators.h"

inline std::streambuf& operator>>(std::streambuf& stream, t_screen_point& point)
{
	t_screen_point result;

	result.x = get<int>(stream);
	result.y = get<int>(stream);
	point = result;
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, t_screen_point const& point)
{
	put<int>(stream, point.x);
	put<int>(stream, point.y);
	return stream;
}

#endif
