// Finds the ways of a creature over the battlefield.
//
// Evidence: the constructor (0x0060c700) and get_path_finder (0x005f7ad0, which knows the
// size 0x54) give the layout.
#ifndef COMBAT_PATH_FINDER_H
#define COMBAT_PATH_FINDER_H

#include "combat_path_finder_base.h"

class t_combat_creature;
struct t_map_rect_2d;

class t_combat_path_finder : public t_combat_path_finder_base
{
public:
	t_combat_path_finder(t_combat_creature const& creature, bool ignores_targets);

	void set_teleporting(bool value)
	{
		m_is_teleporting = value;
	}

protected:
	virtual void generate_paths();

	bool contains_quicksand(t_map_point_2d const& point) const; // not in Complete, no source yet
	bool contains_water(t_map_point_2d const& point) const;     // not in Complete, no source yet
	void initialize();
	void initialize_tower(t_map_rect_2d const& rect, t_map_point_2d const& step);
	void tower_initialization(); // for a creature on a tower

	t_combat_creature const* m_creature;
	bool                     m_is_teleporting;
	bool                     m_ignores_targets; // as if those who can be attacked were dead already
}; // SIZE(t_combat_path_finder, 0x54)

#endif
