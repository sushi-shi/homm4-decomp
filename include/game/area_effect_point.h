// Cells of the battlefield from which an attack or a spell on an area hits the same creatures.
//
// Evidence: the constructor is expanded in generate_base_area_effect_point_set (0x0050D100), generate_ranged (0x005DFF50) sets
// the range factor. The debug map has the names of the functions; the first number has no name there. The numbers of the shapes
// come from the radius that 0x0050D100 takes for them, and from the two that generate_ranged asks for.
#ifndef AREA_EFFECT_POINT_H
#define AREA_EFFECT_POINT_H

#include "combat_creature_set.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "map_point_2d_list.h"

enum t_area_effect_shape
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

// Not yet right: in the original it is also a t_uncopyable, privately.
//
// Evidence: the type information (0x009A5550) has both bases. With the second one our constructor costs the inliner 129; 0x0050D100 and
// 0x005DFF50 expand everything only when it costs 119 or less. So another part of it is dearer than in the original.
class t_area_effect_point : public t_counted_object
{
public:
	t_area_effect_point()
		: m_unknown_24(0), m_range_factor(0)
	{
	}

	void add_creature(t_counted_ptr<t_combat_creature> creature)
	{
		m_affected_list.insert(creature);
	}
	void add_point(t_map_point_2d const& point)
	{
		m_point_list.push_back(point);
	}
	t_combat_creature_set const& get_affected_list() const
	{
		return m_affected_list;
	}
	t_map_point_2d_list const& get_point_list() const
	{
		return m_point_list;
	}
	int get_range_factor() const
	{
		return m_range_factor;
	}
	void set_range_factor(int factor)
	{
		m_range_factor = factor;
	}

private:
	t_map_point_2d_list   m_point_list;
	t_combat_creature_set m_affected_list;
	int                   m_unknown_24;
	int                   m_range_factor;
};

// Points that affect the same creatures are equal.
//
// Evidence: in 2002 different range factors decided first. The game has no code for that, but insert (0x00510A10) wants 20 tuples
// or more for something here that leaves none.
class t_area_effect_set_predicate
{
public:
	bool operator()(t_counted_ptr<t_area_effect_point> const& left, t_counted_ptr<t_area_effect_point> const& right) const
	{
		return left->get_affected_list() < right->get_affected_list();
	}
};

typedef std::set<t_counted_ptr<t_area_effect_point>, t_area_effect_set_predicate> t_area_effect_point_set;

#endif
