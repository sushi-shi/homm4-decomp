// The part of the adventure map that only knows tiles and the places and images of objects.
//
// Evidence: only what the units matched so far need is described. The debug map has the names.
#ifndef ABSTRACT_ADVENTURE_MAP_H
#define ABSTRACT_ADVENTURE_MAP_H

#include "abstract_tile.h"
#include "copy_on_write_ptr.h"
#include "screen_point.h"

class t_abstract_adventure_map
{
public:
	virtual ~t_abstract_adventure_map();

	t_screen_point get_view_size() const;

protected:
	t_abstract_adventure_map();
	t_abstract_adventure_map(t_abstract_adventure_map const& other);

private:
	class t_impl;

	t_copy_on_write_ptr<t_impl> m_impl;
};

#endif
