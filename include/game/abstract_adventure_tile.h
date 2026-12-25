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

class t_abstract_adventure_map;

class t_abstract_adventure_tile_vertex : public t_abstract_tile_vertex
{
};

class t_abstract_adventure_tile : public t_abstract_tile
{
public:
	bool is_land() const;
	// Evidence: the name is ours. In the debug build only the map had the function; its callers in
	// the game have one more copied call.
	bool is_ocean() const
	{
		return !is_land();
	}
	bool is_river() const;
	int  get_intersecting_object_count() const
	{
		return m_intersecting_object_ids->size();
	}
	int get_intersecting_object_id(int arg) const
	{
		assert(arg >= 0 && arg < get_intersecting_object_count());
		return (*m_intersecting_object_ids)[arg];
	}

private:
	friend class t_abstract_adventure_map;

	void add_intersecting_object_id(int object_id);
	void remove_intersecting_object_id(int object_id);

	t_copy_on_write_ptr<std::vector<int> > m_intersecting_object_ids; // sorted
}; // SIZE(t_abstract_adventure_tile, 0xc)

#endif
