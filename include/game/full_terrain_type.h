// A kind of terrain with its variant, such as lush or dry grass.
//
// Evidence: the name of the class stands in the type information of the map editor. The names of
// the members and of the file are ours; the file is one of the game's, because the calculator of
// the transitions uses the class too.
#ifndef FULL_TERRAIN_TYPE_H
#define FULL_TERRAIN_TYPE_H

#include "terrain.h"

class t_full_terrain_type
{
public:
	t_full_terrain_type()
	{
	}
	t_full_terrain_type(t_terrain_type type, int subtype)
		: m_type(type), m_subtype(subtype)
	{
		assert(m_type >= 0 && m_type < k_terrain_count);
		assert(m_subtype >= 0 && m_subtype < get_terrain_subtype_count(m_type));
	}

	int get_subtype() const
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
	int            m_subtype;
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
