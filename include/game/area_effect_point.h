// Cells of the battlefield from which an attack or a spell on an area hits the same creatures.
//
// Evidence: the constructor is expanded in generate_base_area_effect_point_set (0x0050d100),
// generate_ranged (0x005dff50) sets the range factor. The debug map has the names of the functions;
// the first number has no name there. The numbers of the shapes come from the radius that
// 0x0050d100 takes for them, and from the two that generate_ranged asks for. 0 and 1 have neither:
// no caller asks for them, and 0x0050d100 asserts that nobody does.
// The order of the functions in both builds says that the members are defined behind the class, that
// map_point_3d.h is read before it and that the lists of its members have no constructors of their own.
#ifndef AREA_EFFECT_POINT_H
#define AREA_EFFECT_POINT_H

#include "combat_creature_set.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "map_point_2d_list.h"
#include "map_point_3d.h"
#include "uncopyable.h"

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

// Evidence: the type information of Complete (0x009a5550) and the debug build have both bases.
class t_area_effect_point : public t_counted_object, private t_uncopyable
{
public:
	t_area_effect_point()
		: m_unknown_24(0), m_range_factor(0)
	{
	}

	void add_creature(t_counted_ptr<t_combat_creature> creature);
	void add_point(t_map_point_2d const& point);
	t_combat_creature_set const& get_affected_list() const;
	void set_range_factor(int factor);
	int get_range_factor() const;
	t_map_point_2d_list const& get_point_list() const;

private:
	t_map_point_2d_list   m_point_list;
	t_combat_creature_set m_affected_list;
	int                   m_unknown_24; // Dead in retail (never read): always 0; neither the debug build nor Complete names it
	int                   m_range_factor;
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

inline void t_area_effect_point::set_range_factor(int factor)
{
	m_range_factor = factor;
}

inline int t_area_effect_point::get_range_factor() const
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
//
// Evidence: SP5 leaves the comparison out. The compiler of the Chinese edition keeps it, and in
// _Insert (0x00512cd0) of that edition both sides are the factor of the left point. The debug build
// has the same calls and distances.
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
