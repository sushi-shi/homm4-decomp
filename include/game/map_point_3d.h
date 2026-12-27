// A place on the battlefield with its height above the ground.
#ifndef MAP_POINT_3D_H
#define MAP_POINT_3D_H

#include "fixed_ints.h"
#include "map_point_2d.h"

struct t_map_point_3d : public t_map_point_2d
{
	t_map_point_3d()
		: height(0)
	{
	}
	t_map_point_3d(i32 new_row, i32 new_column, i32 new_height)
		: t_map_point_2d(new_row, new_column), height(new_height)
	{
	}
	t_map_point_3d(t_map_point_2d const& point, i32 new_height)
		: t_map_point_2d(point), height(new_height)
	{
	}

	t_map_point_3d& operator+=(t_map_point_2d const& other)
	{
		t_map_point_2d::operator+=(other);
		return *this;
	}
	t_map_point_3d& operator+=(t_map_point_3d const& other)
	{
		t_map_point_2d::operator+=(other);
		height += other.height;
		return *this;
	}
	t_map_point_3d& operator-=(t_map_point_2d const& other)
	{
		t_map_point_2d::operator-=(other);
		return *this;
	}
	t_map_point_3d& operator-=(t_map_point_3d const& other)
	{
		t_map_point_2d::operator-=(other);
		height -= other.height;
		return *this;
	}
	t_map_point_3d& operator*=(i32 factor)
	{
		column *= factor;
		row *= factor;
		height *= factor;
		return *this;
	}
	t_map_point_3d& operator/=(i32 divisor)
	{
		column /= divisor;
		row /= divisor;
		height /= divisor;
		return *this;
	}
	t_map_point_3d& operator<<=(i32 shift)
	{
		column <<= shift;
		row <<= shift;
		height <<= shift;
		return *this;
	}
	t_map_point_3d& operator>>=(i32 shift)
	{
		column >>= shift;
		row >>= shift;
		height >>= shift;
		return *this;
	}

	i32 height;
};

inline t_map_point_3d operator+(t_map_point_3d const& left, t_map_point_2d const& right)
{
	t_map_point_3d result(left);

	result += right;
	return result;
}

inline t_map_point_3d operator+(t_map_point_3d const& left, t_map_point_3d const& right)
{
	t_map_point_3d result(left);

	result += right;
	return result;
}

inline t_map_point_3d operator-(t_map_point_3d const& left, t_map_point_2d const& right)
{
	t_map_point_3d result(left);

	result -= right;
	return result;
}

inline t_map_point_3d operator-(t_map_point_3d const& left, t_map_point_3d const& right)
{
	t_map_point_3d result(left);

	result -= right;
	return result;
}

inline t_map_point_3d operator*(t_map_point_3d const& point, i32 factor)
{
	t_map_point_3d result(point);

	return result *= factor;
}

inline t_map_point_3d operator/(t_map_point_3d const& point, i32 divisor)
{
	t_map_point_3d result(point);

	return result /= divisor;
}

inline t_map_point_3d operator<<(t_map_point_3d const& point, i32 shift)
{
	t_map_point_3d result(point);

	return result <<= shift;
}

inline t_map_point_3d operator>>(t_map_point_3d const& point, i32 shift)
{
	t_map_point_3d result(point);

	return result >>= shift;
}

inline bool operator==(t_map_point_3d const& left, t_map_point_3d const& right)
{
	return static_cast<t_map_point_2d const&>(left) == right && left.height == right.height;
}

inline bool operator!=(t_map_point_3d const& left, t_map_point_3d const& right)
{
	return !(left == right);
}

inline t_map_point_3d abs(t_map_point_3d point)
{
	point.column = abs(point.column);
	point.row = abs(point.row);
	point.height = abs(point.height);
	return point;
}

inline t_map_point_3d sign_of(t_map_point_3d point)
{
	point.column = sign_of(point.column);
	point.row = sign_of(point.row);
	point.height = sign_of(point.height);
	return point;
}

#endif
