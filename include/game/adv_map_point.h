// A cell of the adventure map.
#ifndef ADV_MAP_POINT_H
#define ADV_MAP_POINT_H

#include <functional>
#include "fixed_ints.h"
#include "map_point_2d.h"
#include "map_point_3d.h"
#include "streambuf_operators.h"

struct t_level_map_point_2d : public t_map_point_2d
{
	t_level_map_point_2d()
		: level(0)
	{
	}
	t_level_map_point_2d(i32 new_row, i32 new_column, i32 new_level)
		: t_map_point_2d(new_row, new_column), level(new_level)
	{
	}
	t_level_map_point_2d(t_map_point_2d const& point, i32 new_level)
		: t_map_point_2d(point), level(new_level)
	{
	}

	t_level_map_point_2d& operator+=(t_map_point_2d const& other)
	{
		t_map_point_2d::operator+=(other);
		return *this;
	}
	t_level_map_point_2d& operator-=(t_level_map_point_2d const& other)
	{
		t_map_point_2d::operator-=(other);
		level -= other.level;
		return *this;
	}

	i32 level;
};

inline bool operator==(t_level_map_point_2d const& left, t_level_map_point_2d const& right)
{
	return static_cast<t_map_point_2d const&>(left) == right && left.level == right.level;
}

inline bool operator!=(t_level_map_point_2d const& left, t_level_map_point_2d const& right)
{
	return !(left == right);
}

namespace std
{
template <>
struct less<t_level_map_point_2d> : public binary_function<t_level_map_point_2d, t_level_map_point_2d, bool>
{
	bool operator()(t_level_map_point_2d const& left, t_level_map_point_2d const& right) const
	{
		return left.level < right.level
		       || (!(right.level < left.level) && less<t_map_point_2d>()(left, right));
	}
};
}

inline t_level_map_point_2d operator+(t_level_map_point_2d const& left, t_map_point_2d const& right)
{
	t_level_map_point_2d result = left;

	result += right;
	return result;
}

inline t_level_map_point_2d operator+(t_map_point_2d const& left, t_level_map_point_2d const& right)
{
	return right + left;
}

inline t_level_map_point_2d operator-(t_level_map_point_2d const& left, t_level_map_point_2d const& right)
{
	t_level_map_point_2d result(left);

	result -= right;
	return result;
}

// The same with the height above the ground.
struct t_level_map_point_3d : public t_map_point_3d
{
	t_level_map_point_3d(t_level_map_point_2d const& point, i32 new_height)
		: t_map_point_3d(point, new_height), level(point.level)
	{
	}

	i32 level;
};

struct t_adv_map_point : public t_level_map_point_2d
{
	t_adv_map_point()
	{
	}
	t_adv_map_point(t_level_map_point_2d const& point, bool new_on_bridge)
		: t_level_map_point_2d(point), on_bridge(new_on_bridge)
	{
	}
	t_adv_map_point(i32 new_row, i32 new_column, i32 new_level, bool new_on_bridge)
	{
		row = new_row;
		column = new_column;
		level = new_level;
		on_bridge = new_on_bridge;
	}

	t_adv_map_point& operator+=(t_map_point_2d const& other)
	{
		t_level_map_point_2d::operator+=(other);
		return *this;
	}
	t_adv_map_point& operator-=(t_level_map_point_2d const& other)
	{
		t_level_map_point_2d::operator-=(other);
		return *this;
	}

	bool on_bridge;
};

inline bool operator==(t_adv_map_point const& left, t_adv_map_point const& right)
{
	return left.row == right.row && left.column == right.column && left.level == right.level && left.on_bridge == right.on_bridge;
}

inline bool operator!=(t_adv_map_point const& left, t_adv_map_point const& right)
{
	return !(left == right);
}

inline t_adv_map_point operator+(t_adv_map_point const& left, t_map_point_2d const& right)
{
	t_adv_map_point result(left);

	result += right;
	return result;
}

inline t_adv_map_point operator+(t_map_point_2d const& left, t_adv_map_point const& right)
{
	return right + left;
}

inline t_adv_map_point operator-(t_adv_map_point const& left, t_level_map_point_2d const& right)
{
	t_adv_map_point result(left);

	result -= right;
	return result;
}

// Binary reading and writing: row, column and level as integers of 32 bits, and
// if it is on a bridge.
inline std::streambuf& operator<<(std::streambuf& stream, t_adv_map_point const& point)
{
	put<i32>(stream, point.row);
	put<i32>(stream, point.column);
	put<i32>(stream, point.level);
	put(stream, point.on_bridge);
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, t_adv_map_point& point)
{
	point.row = get<i32>(stream);
	point.column = get<i32>(stream);
	point.level = get<i32>(stream);
	point.on_bridge = get<bool>(stream);
	return stream;
}

#endif
