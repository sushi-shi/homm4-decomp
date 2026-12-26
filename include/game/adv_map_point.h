// A cell of the adventure map.
//
// Evidence: the debug map has the names of the classes and their constructors. The name of
// the bool is ours: with it a cell counts as free if it has a bridge, and without it if
// nothing blocks the ground.
#ifndef ADV_MAP_POINT_H
#define ADV_MAP_POINT_H

#include <functional>
#include "map_point_2d.h"
#include "map_point_3d.h"
#include "streambuf_operators.h"

struct t_level_map_point_2d : public t_map_point_2d
{
	t_level_map_point_2d()
		: level(0)
	{
	}
	t_level_map_point_2d(int new_row, int new_column, int new_level)
		: t_map_point_2d(new_row, new_column), level(new_level)
	{
	}
	t_level_map_point_2d(t_map_point_2d const& point, int new_level)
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

	int level;
}; // SIZE(t_level_map_point_2d, 0xc)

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
// Evidence: the debug map has this functor and no operator< of the class.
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
	t_level_map_point_3d(t_level_map_point_2d const& point, int new_height)
		: t_map_point_3d(point, new_height), level(point.level)
	{
	}

	int level;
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
	t_adv_map_point(int new_row, int new_column, int new_level, bool new_on_bridge)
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
}; // SIZE(t_adv_map_point, 0x10)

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
//
// Evidence: in the abstract_town of the debug build put<bool> and get<bool> stand in front of what
// adventure_object_memory_cache.h names. So these functions, the only inline ones with both, are
// read before that header, and the one that writes comes first.
inline std::streambuf& operator<<(std::streambuf& stream, t_adv_map_point const& point)
{
	put<long>(stream, point.row);
	put<long>(stream, point.column);
	put<long>(stream, point.level);
	put(stream, point.on_bridge);
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, t_adv_map_point& point)
{
	point.row = get<long>(stream);
	point.column = get<long>(stream);
	point.level = get<long>(stream);
	point.on_bridge = get<bool>(stream);
	return stream;
}

#endif
