// A layer of an obstacle brush: the obstacles that it places, and where. The first layer lies along
// the border of the painted ground and each further one inside of the one before it.
//
// Evidence: the name of the layer is in the type information. The other names are ours; the
// settings are named after the labels of their dialog. The unit stands between
// obstacle_brush_properties_dialog and obstacle_tool_options_dialog, where the alphabet puts it.
#ifndef OBSTACLE_PAINT_BRUSH_LAYER_H
#define OBSTACLE_PAINT_BRUSH_LAYER_H

#include <iosfwd>
#include <list>
#include <map>
#include <memory>
#include <vector>

#include "adv_map_point.h"
#include "editor_adv_object.h"
#include "handler.h"
#include "isometric_map.h"
#include "obstacle_paint_brush_layer_entry.h"
#include "vector_set.h"

class t_editor_adventure_map;
class t_map_window;
class t_obstacle_brush_layer_map;
struct t_place_object_callback_params;

class t_obstacle_paint_brush_layer
{
public:
	typedef std::list<t_obstacle_paint_brush_layer_entry> t_entry_list;

	t_obstacle_paint_brush_layer()
		: m_width(1), m_outer_extension(0), m_fill_factor(100)
	{
	}

	t_entry_list::iterator add_entry(int position, t_obstacle_paint_brush_layer_entry const& entry);
	t_entry_list&          get_entries()
	{
		return m_entries;
	}
	t_entry_list const& get_entries() const
	{
		return m_entries;
	}
	t_obstacle_paint_brush_layer_entry& get_entry(int index)
	{
		t_entry_list::iterator position = m_entries.begin();

		std::advance(position, index);
		return *position;
	}
	unsigned char get_fill_factor() const
	{
		return m_fill_factor;
	}
	unsigned char get_outer_extension() const
	{
		return m_outer_extension;
	}
	static unsigned short get_version();
	unsigned short        get_width() const
	{
		return m_width;
	}
	void move_entry(int from, int to);
	// Fills the tiles of the layer that nothing covers yet. False if there is
	// nothing to place there.
	bool paint(t_map_window& window, t_editor_adventure_map& adventure_map, t_vector_set<int>& object_ids,
	           std::vector<t_vector_set<t_map_point_2d> >& points, std::map<int, int>& height_changes,
	           t_obstacle_brush_layer_map const& layer_map, int layer, t_isometric_map<bool>& occupied_tiles,
	           t_handler_1<t_place_object_callback_params&> place_object) const;
	bool read(std::streambuf& stream, unsigned short version, unsigned short entry_version, int object_version,
	          t_adv_object_source source, t_adv_object_type_change_set& accepted_changes);
	void remove_entry(int position);
	void set_fill_factor(int fill_factor)
	{
		m_fill_factor = fill_factor;
	}
	// Retail bug: the dialog lets the reach go up to 255, and paint asks t_ring_calculator for a
	// ring of twice that plus one. Its tables end at a diameter of 205, so a reach above 102
	// reads behind them. For 28 numbers, such as 111 and 200, a 0 stands there, and the layer
	// stays empty. The others still give 11 tiles or more, as much as any object needs.
	void set_outer_extension(int outer_extension)
	{
		m_outer_extension = outer_extension;
	}
	void set_width(int width)
	{
		m_width = width;
	}
	bool write(std::streambuf& stream) const;

private:
	unsigned short m_width; // in tiles
	t_entry_list   m_entries;
	// The tiles (o) that an obstacle may cover beside each tile (#) of the layer:
	//
	//   m_outer_extension   1            2
	//                                  o o o
	//                     o o o      o o o o o
	//                     o # o      o o # o o
	//                     o o o      o o o o o
	//                                  o o o
	unsigned char  m_outer_extension; // by how many tiles an obstacle may reach out of the layer
	unsigned char  m_fill_factor;     // in percent
}; // SIZE(t_obstacle_paint_brush_layer, 0x14)

#endif
