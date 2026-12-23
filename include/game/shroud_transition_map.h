// The borders between the visible and the dark tiles of the adventure map, as one player sees them.
//
// Evidence: only what the headers need is described. The debug map has the names of the classes.
#ifndef SHROUD_TRANSITION_MAP_H
#define SHROUD_TRANSITION_MAP_H

#include <vector>

#include "copy_on_write_ptr.h"
#include "isometric_map.h"
#include "tile_size.h"

class t_shroud_transition
{
private:
	unsigned m_data;
};

class t_shroud_transition_map : public t_isometric_map<t_copy_on_write_ptr<std::vector<t_shroud_transition> > >
{
public:
	t_shroud_transition_map(int size, int level_count)
		: t_isometric_map<t_copy_on_write_ptr<std::vector<t_shroud_transition> > >(
			  size, 32, level_count, t_copy_on_write_ptr<std::vector<t_shroud_transition> >())
	{
	}
};

#endif
