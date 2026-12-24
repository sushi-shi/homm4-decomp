// Binary reading and writing of places on the screen: x and y as two integers of 32 bits.
#ifndef STREAMBUF_SCREEN_POINT_H
#define STREAMBUF_SCREEN_POINT_H

#include "screen_point.h"
#include "streambuf_operators.h"

inline std::streambuf& operator>>(std::streambuf& stream, t_screen_point& point)
{
	t_screen_point result;

	result.x = get<long>(stream);
	result.y = get<long>(stream);
	point = result;
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, t_screen_point const& point)
{
	put<long>(stream, point.x);
	put<long>(stream, point.y);
	return stream;
}

#endif
