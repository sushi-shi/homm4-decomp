// A tile of the adventure map with the objects that cover it.
//
// Evidence: only what the headers need is described. The debug map has the names of the functions
// and classes.
#ifndef ABSTRACT_ADVENTURE_TILE_H
#define ABSTRACT_ADVENTURE_TILE_H

#include <assert.h>
#include <vector>

#include "abstract_tile.h"
#include "copy_on_write_ptr.h"

class t_abstract_adventure_tile_vertex : public t_abstract_tile_vertex
{
};

class t_abstract_adventure_tile : public t_abstract_tile
{
public:
	t_abstract_adventure_tile()
	{
	}

	bool is_land() const;
	int  get_intersecting_object_count() const
	{
		return m_intersecting_object_ids->size();
	}
	int get_intersecting_object_id(int index) const
	{
		assert(index >= 0 && index < get_intersecting_object_count());
		return (*m_intersecting_object_ids)[index];
	}

private:
	t_copy_on_write_ptr<std::vector<int> > m_intersecting_object_ids;
};

#endif
