// Finds the best palette for the colors of a picture.
//
// Dead in retail (never used): a tool of the artists used it.
//
// Evidence: the names of the functions and the types of all parameters are those of the debug
// build. create(), get_index() and set_reserved_colors() are not in the source, see absent.tsv.
// create() has one body that agrees with its size and with the place of all 67 calls. It proves
// the types of all members but not their order, except that the table comes first. The names of
// the members are ours.
#ifndef PALETTE_CREATOR_H
#define PALETTE_CREATOR_H

#include <list>
#include <vector>

#include "color_count.h"
#include "color_cube.h"
#include "counted_ptr.h"
#include "pixel_24.h"

// A place of the tree that leads from any color to its index in the palette. Each cut of a cube
// turns a leaf into a fork.
//
// Evidence: the debug build names the type. create() sets all six members; which stands where,
// and their names, are a guess.
struct t_color_tree
{
	t_axis m_axis;
	int    m_value; // colors below it go to the left
	int    m_left;  // in the tree
	int    m_right;
	int    m_index; // in the palette, for a leaf
	bool   m_leaf;
};

class t_palette_creator
{
public:
	// use_all: each color gets a place of its own in the palette.
	void create(int count, int reserved, bool use_all);
	int  get_index(t_pixel_24 const& color);

protected:
	enum
	{
		k_table_size = 256
	};

	t_color_count* find(t_pixel_24 const& color, bool add); // NULL if it is not there and not added
	void           set_reserved_colors(int count);

	std::vector<t_counted_ptr<t_color_count> > m_table[k_table_size]; // by hash, sorted by color
	std::list<t_counted_ptr<t_color_count> >   m_colors;              // in order of appearance
	std::vector<t_color_cube>                  m_cubes;               // one for each color
	std::vector<t_pixel_24>                    m_palette;             // reserved colors first
	std::vector<t_color_tree>                  m_tree;
};

#endif
