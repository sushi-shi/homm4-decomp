// Finds places on the battlefield that a large creature cannot reach because
// obstacles stand in the way.
//
// Evidence: the names of the class and its functions are those of the debug build, those
// of the members are ours.
#ifndef COMBAT_OBSTRUCTION_FINDER_H
#define COMBAT_OBSTRUCTION_FINDER_H

#include "combat_path_finder_base.h"

class t_combat_obstruction_finder : public t_combat_path_finder_base
{
public:
	t_combat_obstruction_finder(t_battlefield& battlefield, bool is_siege);

	bool find_obstruction(t_map_point_2d& result); // false if there is none
	void get_path(t_map_point_2d const& point, t_combat_path& path);
	void seed(t_map_point_2d const& point);

protected:
	virtual void generate_paths();

	t_map_point_2d find_closest_point(t_map_point_2d const& point) const;
	void           initialize();

	t_battlefield& m_battlefield;
	bool           m_is_siege; // only the rows before the wall count
};

#endif
