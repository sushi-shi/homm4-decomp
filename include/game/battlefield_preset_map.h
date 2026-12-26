// A battlefield that was drawn as a whole: its picture, and where one can walk on it.
//
// Evidence: the debug map has the names of the class and its functions. The names
// of the members are ours.
#ifndef BATTLEFIELD_PRESET_MAP_H
#define BATTLEFIELD_PRESET_MAP_H

#include <streambuf>

#include "battlefield_passablity_map.h"
#include "bitmap_group.h"
#include "counted_ptr.h"
#include "resource_traits.h"

class t_battlefield_preset_map
{
public:
	t_battlefield_preset_map();
	virtual ~t_battlefield_preset_map();

	// Takes the picture of the whole battlefield.
	void initialize_backdrop(t_bitmap_layer_24 const& layer);
	void initialize_passability_map(int size, int tile_height, t_screen_point const& view_size);
	// Dead in retail (never called), so its body is not known: which cells of the map can be
	// walked on, by three pictures.
	//
	// Evidence: the debug build has it. Complete has the constant of write(), so the part of this
	// class that makes a map was still in the source.
	void calculate_passability_map(t_bitmap_layer_24 const&, t_bitmap_layer_24 const&, t_bitmap_layer_24 const&,
	                               t_screen_rect rect);
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

private:
	friend class t_battlefield_preset_map_in_game;

	t_counted_ptr<t_battlefield_passablity_map> m_passability_map;
	t_bitmap_group_24                           m_bitmap_group;
};

template <>
class t_resource_traits<t_battlefield_preset_map>
{
public:
	static char const prefix[];
	static char const extension[];
};

#endif
