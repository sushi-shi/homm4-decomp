// An obstacle that a layer of a brush can place, and how often it does so beside the others of the
// layer.
#ifndef OBSTACLE_PAINT_BRUSH_LAYER_ENTRY_H
#define OBSTACLE_PAINT_BRUSH_LAYER_ENTRY_H

#include <iosfwd>
#include <memory>

#include "fixed_ints.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "owned_ptr.h"

class t_obstacle_paint_brush_layer_entry
{
public:
	// A relative weight among the obstacles in this layer.
	t_obstacle_paint_brush_layer_entry(std::unique_ptr<t_editor_adv_object> object, i32 weight = 100);
	t_obstacle_paint_brush_layer_entry(i32 weight = 100);
	t_obstacle_paint_brush_layer_entry(t_obstacle_paint_brush_layer_entry const& other);
	~t_obstacle_paint_brush_layer_entry();

	t_obstacle_paint_brush_layer_entry& operator=(t_obstacle_paint_brush_layer_entry const& other);

	i32 get_weight() const
	{
		return m_weight;
	}
	t_editor_adv_object* get_object()
	{
		return m_object.get();
	}
	t_editor_adv_object const* get_object() const
	{
		return m_object.get();
	}
	static u16 get_version();
	bool read(std::streambuf& stream, u16 version, i32 object_version, t_adv_object_source source,
           t_adv_object_type_change_set& accepted_changes);
	void set_weight(i32 weight)
	{
		m_weight = weight;
	}
	void set_object(t_editor_adv_object const& object);
	bool write(std::streambuf& stream) const;

private:
	static std::unique_ptr<t_editor_adv_object> copy_object(t_obstacle_paint_brush_layer_entry const& entry);

	t_owned_ptr<t_editor_adv_object> m_object;
	i32                              m_weight;
};

#endif
