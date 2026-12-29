// An obstacle that a layer of a brush can place, and how often it does so beside the others of the
// layer.
//
// Evidence: the name of the class is in the type information. The names of the members and of the
// file are ours; the unit stands between obstacle_brush_properties_dialog and
// obstacle_tool_options_dialog, where the alphabet puts it.
#ifndef OBSTACLE_PAINT_BRUSH_LAYER_ENTRY_H
#define OBSTACLE_PAINT_BRUSH_LAYER_ENTRY_H

#include <iosfwd>
#include <memory>

#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "owned_ptr.h"

class t_obstacle_paint_brush_layer_entry
{
public:
	// A relative weight among the obstacles in this layer.
	t_obstacle_paint_brush_layer_entry(std::auto_ptr<t_editor_adv_object> object, int frequency = 100);
	t_obstacle_paint_brush_layer_entry(int frequency = 100);
	t_obstacle_paint_brush_layer_entry(t_obstacle_paint_brush_layer_entry const& other);
	~t_obstacle_paint_brush_layer_entry();

	t_obstacle_paint_brush_layer_entry& operator=(t_obstacle_paint_brush_layer_entry const& other);

	int get_frequency() const
	{
		return m_frequency;
	}
	t_editor_adv_object* get_object()
	{
		return m_object.get();
	}
	t_editor_adv_object const* get_object() const
	{
		return m_object.get();
	}
	static unsigned short get_version();
	bool read(std::streambuf& stream, unsigned short version, int object_version, t_adv_object_source source,
	          t_adv_object_type_change_set& accepted_changes);
	void set_frequency(int frequency)
	{
		m_frequency = frequency;
	}
	void set_object(t_editor_adv_object const& object);
	bool write(std::streambuf& stream) const;

private:
	static std::auto_ptr<t_editor_adv_object> copy_object(t_obstacle_paint_brush_layer_entry const& entry);

	t_owned_ptr<t_editor_adv_object> m_object;
	int                              m_frequency;
}; // SIZE(t_obstacle_paint_brush_layer_entry, 0x8)

#endif
