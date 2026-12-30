// A kind of terrain with its variant, such as lush or dry grass.
#ifndef FULL_TERRAIN_TYPE_H
#define FULL_TERRAIN_TYPE_H

#include "fixed_ints.h"
#include "terrain.h"

class t_full_terrain_type
{
public:
	t_full_terrain_type()
	{
	}
	t_full_terrain_type(t_terrain_type type, i32 subtype)
		: m_type(type), m_subtype(subtype)
	{
		assert(m_type >= 0 && m_type < k_terrain_count);
		assert(m_subtype >= 0 && m_subtype < get_terrain_subtype_count(m_type));
	}

	i32 get_subtype() const
	{
		return m_subtype;
	}
	t_terrain_type get_type() const
	{
		return m_type;
	}
	operator t_terrain_type() const
	{
		return m_type;
	}

private:
	t_terrain_type m_type;
	i32            m_subtype;
};

inline bool operator==(t_full_terrain_type const& left, t_full_terrain_type const& right)
{
	return left.get_type() == right.get_type() && left.get_subtype() == right.get_subtype();
}

inline bool operator!=(t_full_terrain_type const& left, t_full_terrain_type const& right)
{
	return !(left == right);
}

#endif
