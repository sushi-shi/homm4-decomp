// The part of the adventure map that only knows tiles and the places and images of objects.
//
// Evidence: only what the units matched so far need is described. The debug map has the names. The order of the virtual
// functions is that of the tables 0x009705dc and 0x00979aec, which go on behind the last one here.
#ifndef ABSTRACT_ADVENTURE_MAP_H
#define ABSTRACT_ADVENTURE_MAP_H

#include "abstract_tile.h"
#include "copy_on_write_ptr.h"
#include "screen_point.h"

class t_abstract_adv_object;
struct t_level_map_point_2d;

class t_abstract_adventure_map
{
public:
	virtual ~t_abstract_adventure_map();

	virtual int compute_height(t_abstract_adv_object const& object, t_level_map_point_2d const& point) const;
	// The objects have numbers. -1 stands for none.
	virtual int                          get_first_object_id() const = 0;
	virtual int                          get_last_object_id() const = 0;
	virtual int                          get_next_object_id(int object_id) const = 0;
	virtual t_abstract_adv_object&       get_object(int object_id) = 0;
	virtual t_abstract_adv_object const& get_object(int object_id) const = 0;

	t_screen_point get_view_size() const;

protected:
	t_abstract_adventure_map();
	t_abstract_adventure_map(t_abstract_adventure_map const& other);

private:
	class t_impl;

	t_copy_on_write_ptr<t_impl> m_impl;
};

#endif
