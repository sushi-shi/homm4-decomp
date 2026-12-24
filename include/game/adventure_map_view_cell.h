// A cell of the view of the adventure map, 32 pixels wide and high, with the images that reach into it.
//
// Evidence: only what the readers of a cell need is described. The debug map has the names of the functions and classes.
#ifndef ADVENTURE_MAP_VIEW_CELL_H
#define ADVENTURE_MAP_VIEW_CELL_H

#include <iterator>
#include <vector>

#include "copy_on_write_ptr.h"

class t_adventure_map_view_cell
{
public:
	// One of the parts that an object is drawn in.
	struct t_object_subimage_info
	{
		t_object_subimage_info(int new_object_id, int new_subimage)
			: object_id(new_object_id), subimage(new_subimage)
		{
		}

		int object_id;
		int subimage;
	};
	typedef std::reverse_iterator<t_object_subimage_info const*, t_object_subimage_info, t_object_subimage_info const&,
	                              t_object_subimage_info const*, int>
		t_const_reverse_iterator;

	virtual ~t_adventure_map_view_cell()
	{
	}

	// From the farthest to the nearest.
	t_object_subimage_info const* object_subimage_begin() const
	{
		return m_object_subimages->begin();
	}
	t_object_subimage_info const* object_subimage_end() const
	{
		return m_object_subimages->end();
	}
	t_const_reverse_iterator object_subimage_rbegin() const
	{
		return t_const_reverse_iterator(object_subimage_end());
	}
	t_const_reverse_iterator object_subimage_rend() const
	{
		return t_const_reverse_iterator(object_subimage_begin());
	}
	t_object_subimage_info* object_subimage_begin()
	{
		return m_object_subimages->begin();
	}
	t_object_subimage_info* object_subimage_end()
	{
		return m_object_subimages->end();
	}
	t_object_subimage_info* object_subimage_erase(t_object_subimage_info* position)
	{
		return m_object_subimages->erase(position);
	}
	t_object_subimage_info* object_subimage_insert(t_object_subimage_info* position, t_object_subimage_info info)
	{
		return m_object_subimages->insert(position, info);
	}

	// The numbers of the objects whose shadows reach into the cell.
	int const* shadow_begin() const
	{
		return m_shadows->begin();
	}
	int const* shadow_end() const
	{
		return m_shadows->end();
	}
	void       shadow_erase(int object_id);
	int const* shadow_insert(int object_id); // each object is there once

private:
	t_copy_on_write_ptr<std::vector<t_object_subimage_info> > m_object_subimages;
	t_copy_on_write_ptr<std::vector<int> >                    m_shadows;
};

#endif
