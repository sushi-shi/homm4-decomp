// A cell of a map without its level, or a distance in cells.
#ifndef MAP_POINT_2D_H
#define MAP_POINT_2D_H

struct t_map_point_2d
{
	t_map_point_2d()
		: column(0), row(0)
	{
	}
	t_map_point_2d(int new_column, int new_row)
		: column(new_column), row(new_row)
	{
	}

	t_map_point_2d& operator+=(t_map_point_2d const& other)
	{
		column += other.column;
		row += other.row;
		return *this;
	}
	t_map_point_2d& operator-=(t_map_point_2d const& other)
	{
		column -= other.column;
		row -= other.row;
		return *this;
	}
	t_map_point_2d& operator|=(t_map_point_2d const& other)
	{
		column |= other.column;
		row |= other.row;
		return *this;
	}
	t_map_point_2d& operator&=(int mask)
	{
		column &= mask;
		row &= mask;
		return *this;
	}
	t_map_point_2d& operator*=(int factor)
	{
		column *= factor;
		row *= factor;
		return *this;
	}
	t_map_point_2d& operator/=(int divisor)
	{
		column /= divisor;
		row /= divisor;
		return *this;
	}
	t_map_point_2d& operator<<=(int shift)
	{
		column <<= shift;
		row <<= shift;
		return *this;
	}
	t_map_point_2d& operator>>=(int shift)
	{
		column >>= shift;
		row >>= shift;
		return *this;
	}

	int column;
	int row;
};

inline bool operator==(t_map_point_2d const& left, t_map_point_2d const& right)
{
	return left.column == right.column && left.row == right.row;
}

inline bool operator!=(t_map_point_2d const& left, t_map_point_2d const& right)
{
	return !(left == right);
}

inline bool operator<(t_map_point_2d const& left, t_map_point_2d const& right)
{
	return left.column < right.column || (!(right.column < left.column) && left.row < right.row);
}

inline t_map_point_2d operator+(t_map_point_2d const& left, t_map_point_2d const& right)
{
	t_map_point_2d result = left;

	result += right;
	return result;
}

inline t_map_point_2d operator-(t_map_point_2d const& left, t_map_point_2d const& right)
{
	t_map_point_2d result = left;

	result -= right;
	return result;
}

inline t_map_point_2d operator|(t_map_point_2d const& left, t_map_point_2d const& right)
{
	t_map_point_2d result = left;

	result |= right;
	return result;
}

inline t_map_point_2d operator&(t_map_point_2d const& point, int const& mask)
{
	t_map_point_2d result = point;

	result &= mask;
	return result;
}

inline t_map_point_2d operator*(t_map_point_2d const& point, int factor)
{
	t_map_point_2d result = point;

	result *= factor;
	return result;
}

inline t_map_point_2d operator/(t_map_point_2d const& point, int divisor)
{
	t_map_point_2d result = point;

	result /= divisor;
	return result;
}

inline t_map_point_2d operator<<(t_map_point_2d const& point, int shift)
{
	t_map_point_2d result = point;

	result <<= shift;
	return result;
}

inline t_map_point_2d operator>>(t_map_point_2d const& point, int shift)
{
	t_map_point_2d result = point;

	result >>= shift;
	return result;
}

#endif
