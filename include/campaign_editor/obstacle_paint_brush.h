// A brush that covers painted ground with obstacles. Its layers lie inside of each other, the
// first one along the border.
//
// Evidence: the name of the class is in the type information. The names of the members and of the
// file are ours; the functions stand in the order of the alphabet. The list of the brushes has the
// initializers of editor_adventure_map.h, so this header reads it.
#ifndef OBSTACLE_PAINT_BRUSH_H
#define OBSTACLE_PAINT_BRUSH_H

#include <iosfwd>
#include <list>
#include <map>
#include <string>
#include <vector>

#include "counted_ptr.h"
#include "editor_adventure_map.h"
#include "handler.h"
#include "obstacle_brush_layer_map.h"
#include "obstacle_paint_brush_layer.h"
#include "vector_set.h"

class t_map_window;

// Evidence: a class of its own, because there are two destructors, 0x604c80 and that of std::list
// at 0x602810, and the constructor 0x603dd0 takes nothing.
class t_obstacle_paint_brush_layer_list : public std::list<t_obstacle_paint_brush_layer>
{
};

class t_obstacle_paint_brush
{
public:
	typedef t_obstacle_paint_brush_layer_list t_layer_list;

	// A new brush has one layer.
	t_obstacle_paint_brush()
	{
		m_layers.push_back(t_obstacle_paint_brush_layer());
	}

	// In front of a layer.
	void add_layer(t_layer_list::iterator position);
	// The layer of each tile of the obstacle area, or null if nothing is in it. With `is_current`
	// it is the area that is selected now, otherwise the one that was kept for painting.
	t_counted_ptr<t_obstacle_brush_layer_map> create_layer_map(t_editor_adventure_map const& adventure_map,
	                                                           bool                          is_current) const;
	void                                      erase_layer(t_layer_list::iterator position);
	std::string const&                        get_description() const
	{
		return m_description;
	}
	t_layer_list::iterator begin()
	{
		return m_layers.begin();
	}
	t_layer_list::iterator end()
	{
		return m_layers.end();
	}
	t_layer_list& get_layers()
	{
		return m_layers;
	}
	t_layer_list const& get_layers() const
	{
		return m_layers;
	}
	std::string const& get_name() const
	{
		return m_name;
	}
	static unsigned short get_version();
	void                  move_layer(int from, int to);
	// Fills the kept obstacle area. False if there is none, or if a layer has nothing to place.
	bool paint(t_map_window& window, t_editor_adventure_map& adventure_map, t_vector_set<int>& object_ids,
	           std::vector<t_vector_set<t_map_point_2d> >& points, std::map<int, int>& height_changes,
	           t_handler_1<t_place_object_callback_params&> place_object) const;
	bool read(std::streambuf& stream, unsigned short version, unsigned short layer_version, unsigned short entry_version,
	          int object_version, t_adv_object_source source, t_adv_object_type_change_set& accepted_changes);
	void set_description(std::string const& description)
	{
		m_description = description;
	}
	void set_name(std::string const& name)
	{
		m_name = name;
	}
	bool write(std::streambuf& stream) const;

private:
	std::string  m_description;
	t_layer_list m_layers;
	std::string  m_name;
}; // SIZE(t_obstacle_paint_brush, 0x2c)

#endif
