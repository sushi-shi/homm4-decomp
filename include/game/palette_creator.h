// Finds the best palette for the colors of a picture.
//
// Unused: a tool of the artists used it.
#ifndef PALETTE_CREATOR_H
#define PALETTE_CREATOR_H

#include <list>
#include <vector>

#include "fixed_ints.h"
#include "color_count.h"
#include "color_cube.h"
#include "counted_ptr.h"
#include "pixel_24.h"

// A place of the tree that leads from any color to its index in the palette. Each cut of a cube
// turns a leaf into a fork.
struct t_color_tree
{
	t_axis m_axis;
	i32    m_value; // colors below it go to the left
	i32    m_left;  // in the tree
	i32    m_right;
	i32    m_index; // in the palette, for a leaf
	bool   m_leaf;
};

class t_palette_creator
{
public:
	// use_all: each color gets a place of its own in the palette.
	void create(i32 count, i32 reserved, bool use_all);
	i32  get_index(t_pixel_24 const& color);

protected:
	enum
	{
		k_table_size = 256
	};

	t_color_count* find(t_pixel_24 const& color, bool add); // NULL if it is not there and not added
	void           set_reserved_colors(i32 count);

	std::vector<t_counted_ptr<t_color_count> > m_table[k_table_size]; // by hash, sorted by color
	std::list<t_counted_ptr<t_color_count> >   m_colors;              // in order of appearance
	std::vector<t_color_cube>                  m_cubes;               // one for each color
	std::vector<t_pixel_24>                    m_palette;             // reserved colors first
	std::vector<t_color_tree>                  m_tree;
};

#endif
