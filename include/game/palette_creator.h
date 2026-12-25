// Finds the best palette for the colors of a picture.
//
// Dead in retail (never used): a tool of the artists used it.
//
// Evidence: the names of the functions and the types of all parameters are those of the debug
// build. create(), get_index() and set_reserved_colors() are not in the source: their sizes and
// calls do not settle a body. The class has more members, which only these three use: a palette,
// the cubes and a tree of t_color_tree.
#ifndef PALETTE_CREATOR_H
#define PALETTE_CREATOR_H

#include <vector>

#include "color_count.h"
#include "counted_ptr.h"

struct t_pixel_24;

class t_palette_creator
{
public:
	void create(int, int, bool);
	int  get_index(t_pixel_24 const& color);

protected:
	enum
	{
		k_table_size = 256
	};

	t_color_count* find(t_pixel_24 const& color, bool add); // 0 if it is not there and not added
	void           set_reserved_colors(int count);

	std::vector<t_counted_ptr<t_color_count> > m_table[k_table_size]; // by hash, each sorted by color
	std::vector<t_counted_ptr<t_color_count> > m_colors;              // all, in the order in which they came
};

#endif
