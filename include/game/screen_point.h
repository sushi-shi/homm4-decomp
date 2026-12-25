// A place on the screen, or a distance, in pixels.
#ifndef SCREEN_POINT_H
#define SCREEN_POINT_H

#include "streambuf_operators.h"

static double const k_pi = 3.14159265358979323846;

// Dead in retail (never called).
//
// Evidence: the original has k_pi in every unit that includes this header, also where no code uses
// it. VC6 keeps such a constant only when a function names it. The name of the function and what it
// computes are ours.
inline double to_radians(double degrees)
{
	return degrees * k_pi / 180.0;
}

struct t_screen_point
{
	t_screen_point()
		: x(0), y(0)
	{
	}
	t_screen_point(int new_x, int new_y)
		: x(new_x), y(new_y)
	{
	}

	t_screen_point& operator+=(t_screen_point const& other)
	{
		x += other.x;
		y += other.y;
		return *this;
	}
	t_screen_point& operator-=(t_screen_point const& other)
	{
		x -= other.x;
		y -= other.y;
		return *this;
	}
	t_screen_point& operator*=(int factor)
	{
		x *= factor;
		y *= factor;
		return *this;
	}
	t_screen_point& operator/=(int divisor)
	{
		x /= divisor;
		y /= divisor;
		return *this;
	}
	t_screen_point& operator<<=(int shift)
	{
		x <<= shift;
		y <<= shift;
		return *this;
	}
	t_screen_point& operator>>=(int shift)
	{
		x >>= shift;
		y >>= shift;
		return *this;
	}

	int x;
	int y;
}; // SIZE(t_screen_point, 0x8)

inline bool operator==(t_screen_point const& left, t_screen_point const& right)
{
	return left.x == right.x && left.y == right.y;
}

inline bool operator!=(t_screen_point const& left, t_screen_point const& right)
{
	return !(left == right);
}

inline t_screen_point operator+(t_screen_point const& left, t_screen_point const& right)
{
	t_screen_point result(left);

	result += right;
	return result;
}

inline t_screen_point operator-(t_screen_point const& left, t_screen_point const& right)
{
	t_screen_point result(left);

	result -= right;
	return result;
}

inline t_screen_point operator-(t_screen_point const& point)
{
	return t_screen_point(-point.x, -point.y);
}

inline t_screen_point operator*(t_screen_point const& point, int factor)
{
	t_screen_point result(point);

	result *= factor;
	return result;
}

inline t_screen_point operator/(t_screen_point const& point, int divisor)
{
	t_screen_point result(point);

	result /= divisor;
	return result;
}

inline t_screen_point operator<<(t_screen_point const& point, int shift)
{
	t_screen_point result(point);

	result <<= shift;
	return result;
}

inline t_screen_point operator>>(t_screen_point const& point, int shift)
{
	t_screen_point result(point);

	result >>= shift;
	return result;
}

// Binary reading and writing: x and y as two integers of 32 bits.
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
