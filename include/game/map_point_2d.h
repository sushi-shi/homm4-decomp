// A cell of a map without its level, or a distance in cells.
#ifndef MAP_POINT_2D_H
#define MAP_POINT_2D_H

#include <math.h>

#include "screen_point.h"

struct t_map_point_2d
{
	t_map_point_2d()
		: row(0), column(0)
	{
	}
	t_map_point_2d(int new_row, int new_column)
		: row(new_row), column(new_column)
	{
	}

	t_map_point_2d& operator+=(t_map_point_2d const& other)
	{
		row += other.row;
		column += other.column;
		return *this;
	}
	t_map_point_2d& operator-=(t_map_point_2d const& other)
	{
		row -= other.row;
		column -= other.column;
		return *this;
	}
	t_map_point_2d& operator|=(t_map_point_2d const& other)
	{
		row |= other.row;
		column |= other.column;
		return *this;
	}
	t_map_point_2d& operator&=(int mask)
	{
		row &= mask;
		column &= mask;
		return *this;
	}
	t_map_point_2d& operator*=(int factor)
	{
		row *= factor;
		column *= factor;
		return *this;
	}
	t_map_point_2d& operator/=(int divisor)
	{
		row /= divisor;
		column /= divisor;
		return *this;
	}
	t_map_point_2d& operator<<=(int shift)
	{
		row <<= shift;
		column <<= shift;
		return *this;
	}
	t_map_point_2d& operator>>=(int shift)
	{
		row >>= shift;
		column >>= shift;
		return *this;
	}

	int row;
	int column;
}; // SIZE(t_map_point_2d, 0x8)

inline bool operator==(t_map_point_2d const& left, t_map_point_2d const& right)
{
	return left.row == right.row && left.column == right.column;
}

inline bool operator!=(t_map_point_2d const& left, t_map_point_2d const& right)
{
	return !(left == right);
}

inline bool operator<(t_map_point_2d const& left, t_map_point_2d const& right)
{
	return left.row < right.row || (!(right.row < left.row) && left.column < right.column);
}

inline t_map_point_2d operator+(t_map_point_2d const& left, t_map_point_2d const& right)
{
	t_map_point_2d result(left);

	result += right;
	return result;
}

inline t_map_point_2d operator-(t_map_point_2d const& left, t_map_point_2d const& right)
{
	t_map_point_2d result(left);

	result -= right;
	return result;
}

inline t_map_point_2d operator|(t_map_point_2d const& left, t_map_point_2d const& right)
{
	t_map_point_2d result(left);

	result |= right;
	return result;
}

// Evidence: a template, as the reference to the mask in its name says: in the debug build of
// battlefield it stands among the instances of function templates.
template <class t_type>
inline t_map_point_2d operator&(t_map_point_2d const& point, t_type const& mask)
{
	t_map_point_2d result(point);

	result &= mask;
	return result;
}

inline t_map_point_2d operator*(t_map_point_2d const& point, int factor)
{
	t_map_point_2d result(point);

	result *= factor;
	return result;
}

inline t_map_point_2d operator/(t_map_point_2d const& point, int divisor)
{
	t_map_point_2d result(point);

	result /= divisor;
	return result;
}

inline t_map_point_2d operator<<(t_map_point_2d const& point, int shift)
{
	t_map_point_2d result(point);

	result <<= shift;
	return result;
}

inline t_map_point_2d operator>>(t_map_point_2d const& point, int shift)
{
	t_map_point_2d result(point);

	result >>= shift;
	return result;
}

// Of a distance.
inline int distance_squared(t_map_point_2d const& distance)
{
	return distance.row * distance.row + distance.column * distance.column;
}

inline double distance(t_map_point_2d const& offset)
{
	return sqrt(double(offset.row * offset.row + offset.column * offset.column));
}

inline int sign_of(int value)
{
	if (value < 0)
		return -1;
	if (value > 0)
		return 1;
	return 0;
}

inline t_map_point_2d abs(t_map_point_2d point)
{
	point.column = abs(point.column);
	point.row = abs(point.row);
	return point;
}

inline t_map_point_2d sign_of(t_map_point_2d point)
{
	point.column = sign_of(point.column);
	point.row = sign_of(point.row);
	return point;
}

#endif
