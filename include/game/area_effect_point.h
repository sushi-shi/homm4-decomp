// Cells of the battlefield from which an attack or a spell on an area hits the same creatures.
#ifndef AREA_EFFECT_POINT_H
#define AREA_EFFECT_POINT_H

#include "fixed_ints.h"
#include "combat_creature_set.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "map_point_2d_list.h"
#include "map_point_3d.h"
#include "uncopyable.h"

enum t_area_effect_shape : i32
{
	k_area_effect_shape_unknown_0,
	k_area_effect_shape_unknown_1,
	k_area_effect_shape_fire_ring,
	k_area_effect_shape_fireball,
	k_area_effect_shape_ranged_attack,
	k_area_effect_shape_inferno,
	k_area_effect_shape_large_ranged_attack,

	k_num_area_effect_shapes
};

class t_area_effect_point : public t_counted_object, private t_uncopyable
{
public:
	t_area_effect_point()
		: m_unknown_24(0), m_range_factor(0)
	{
	}

	void                         add_creature(t_counted_ptr<t_combat_creature> creature);
	void                         add_point(t_map_point_2d const& point);
	t_combat_creature_set const& get_affected_list() const;
	void                         set_range_factor(i32 factor);
	i32                          get_range_factor() const;
	t_map_point_2d_list const&   get_point_list() const;

private:
	t_map_point_2d_list   m_point_list;
	t_combat_creature_set m_affected_list;
	i32                   m_unknown_24; // Never read: always 0
	i32                   m_range_factor;
};

inline void t_area_effect_point::add_creature(t_counted_ptr<t_combat_creature> creature)
{
	m_affected_list.insert(creature);
}

inline void t_area_effect_point::add_point(t_map_point_2d const& point)
{
	m_point_list.push_back(point);
}

inline t_combat_creature_set const& t_area_effect_point::get_affected_list() const
{
	return m_affected_list;
}

inline void t_area_effect_point::set_range_factor(i32 factor)
{
	m_range_factor = factor;
}

inline i32 t_area_effect_point::get_range_factor() const
{
	return m_range_factor;
}

inline t_map_point_2d_list const& t_area_effect_point::get_point_list() const
{
	return m_point_list;
}

// Retail bug: different range factors were meant to decide first, but the left point is
// compared with itself. So points that affect the same creatures are equal, whatever
// their range factors are.
class t_area_effect_set_predicate
{
public:
	bool operator()(t_counted_ptr<t_area_effect_point> const& left, t_counted_ptr<t_area_effect_point> const& right) const
	{
		if (left->get_range_factor() != left->get_range_factor())
		{
			if (left->get_range_factor() < left->get_range_factor())
				return true;
			else
				return false;
		}
		return left->get_affected_list() < right->get_affected_list();
	}
};

typedef std::set<t_counted_ptr<t_area_effect_point>, t_area_effect_set_predicate> t_area_effect_point_set;

#endif
