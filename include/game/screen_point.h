// A place on the screen, or a distance, in pixels.
#ifndef SCREEN_POINT_H
#define SCREEN_POINT_H

#include "fixed_ints.h"
#include "streambuf_operators.h"

static double const k_pi = 3.14159265358979323846;

// Never called.
inline double to_radians(double degrees)
{
	return degrees * k_pi * (1.0 / 180.0);
}

struct t_screen_point
{
	t_screen_point()
		: x(0), y(0)
	{
	}
	t_screen_point(i32 new_x, i32 new_y)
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
	t_screen_point& operator*=(i32 factor)
	{
		x *= factor;
		y *= factor;
		return *this;
	}
	t_screen_point& operator/=(i32 divisor)
	{
		x /= divisor;
		y /= divisor;
		return *this;
	}
	t_screen_point& operator<<=(i32 shift)
	{
		x <<= shift;
		y <<= shift;
		return *this;
	}
	t_screen_point& operator>>=(i32 shift)
	{
		x >>= shift;
		y >>= shift;
		return *this;
	}

	i32 x;
	i32 y;
};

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

inline t_screen_point operator*(t_screen_point const& point, i32 factor)
{
	t_screen_point result(point);

	result *= factor;
	return result;
}

inline t_screen_point operator/(t_screen_point const& point, i32 divisor)
{
	t_screen_point result(point);

	result /= divisor;
	return result;
}

inline t_screen_point operator<<(t_screen_point const& point, i32 shift)
{
	t_screen_point result(point);

	result <<= shift;
	return result;
}

inline t_screen_point operator>>(t_screen_point const& point, i32 shift)
{
	t_screen_point result(point);

	result >>= shift;
	return result;
}

// Binary reading and writing: x and y as two integers of 32 bits.
inline std::streambuf& operator>>(std::streambuf& stream, t_screen_point& point)
{
	t_screen_point result;

	result.x = get<i32>(stream);
	result.y = get<i32>(stream);
	point = result;
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, t_screen_point const& point)
{
	put<i32>(stream, point.x);
	put<i32>(stream, point.y);
	return stream;
}

#endif
