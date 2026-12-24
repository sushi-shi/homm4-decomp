// A place on the battlefield with its height above the ground.
#ifndef MAP_POINT_3D_H
#define MAP_POINT_3D_H

#include "map_point_2d.h"

struct t_map_point_3d : public t_map_point_2d
{
	t_map_point_3d()
		: height(0)
	{
	}
	t_map_point_3d(int new_row, int new_column, int new_height)
		: t_map_point_2d(new_row, new_column), height(new_height)
	{
	}
	t_map_point_3d(t_map_point_2d const& point, int new_height)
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
	t_map_point_3d& operator*=(int factor)
	{
		row *= factor;
		column *= factor;
		height *= factor;
		return *this;
	}
	t_map_point_3d& operator/=(int divisor)
	{
		row /= divisor;
		column /= divisor;
		height /= divisor;
		return *this;
	}
	t_map_point_3d& operator<<=(int shift)
	{
		row <<= shift;
		column <<= shift;
		height <<= shift;
		return *this;
	}
	t_map_point_3d& operator>>=(int shift)
	{
		row >>= shift;
		column >>= shift;
		height >>= shift;
		return *this;
	}

	int height;
};

inline t_map_point_3d operator+(t_map_point_3d const& left, t_map_point_2d const& right)
{
	t_map_point_3d result = left;

	result += right;
	return result;
}

inline t_map_point_3d operator+(t_map_point_3d const& left, t_map_point_3d const& right)
{
	t_map_point_3d result = left;

	result += right;
	return result;
}

inline t_map_point_3d operator-(t_map_point_3d const& left, t_map_point_3d const& right)
{
	t_map_point_3d result = left;

	result -= right;
	return result;
}

inline t_map_point_3d operator*(t_map_point_3d const& point, int factor)
{
	t_map_point_3d result = point;

	result *= factor;
	return result;
}

inline t_map_point_3d operator/(t_map_point_3d const& point, int divisor)
{
	t_map_point_3d result = point;

	result /= divisor;
	return result;
}

inline t_map_point_3d operator<<(t_map_point_3d const& point, int shift)
{
	t_map_point_3d result = point;

	result <<= shift;
	return result;
}

inline t_map_point_3d operator>>(t_map_point_3d const& point, int shift)
{
	t_map_point_3d result = point;

	result >>= shift;
	return result;
}

#endif
