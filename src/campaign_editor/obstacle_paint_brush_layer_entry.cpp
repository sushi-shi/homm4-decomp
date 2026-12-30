#include "stdafx.h"

#include "obstacle_paint_brush_layer_entry.h"

#include "streambuf_operators.h"

namespace
{
	u16 const k_version = 0;
}

t_obstacle_paint_brush_layer_entry::t_obstacle_paint_brush_layer_entry(std::unique_ptr<t_editor_adv_object> object,
                                                                       i32                                weight)
	: m_object(object), m_weight(weight)
{
}

t_obstacle_paint_brush_layer_entry::t_obstacle_paint_brush_layer_entry(i32 weight)
	: m_weight(weight)
{
}

t_obstacle_paint_brush_layer_entry::t_obstacle_paint_brush_layer_entry(t_obstacle_paint_brush_layer_entry const& other)
	: m_object(copy_object(other)), m_weight(other.m_weight)
{
}

std::unique_ptr<t_editor_adv_object>
t_obstacle_paint_brush_layer_entry::copy_object(t_obstacle_paint_brush_layer_entry const& entry)
{
	if (entry.m_object.get() == NULL)
		return std::unique_ptr<t_editor_adv_object>();
	return std::unique_ptr<t_editor_adv_object>(dynamic_cast<t_editor_adv_object*>(entry.m_object->clone().release()));
}

t_obstacle_paint_brush_layer_entry&
t_obstacle_paint_brush_layer_entry::operator=(t_obstacle_paint_brush_layer_entry const& other)
{
	m_object.swap(t_owned_ptr<t_editor_adv_object>(copy_object(other)));
	m_weight = other.m_weight;
	return *this;
}

t_obstacle_paint_brush_layer_entry::~t_obstacle_paint_brush_layer_entry()
{
}

u16 t_obstacle_paint_brush_layer_entry::get_version()
{
	return k_version;
}

bool t_obstacle_paint_brush_layer_entry::read(std::streambuf& stream, u16 version, i32 object_version,
                                              t_adv_object_source source, t_adv_object_type_change_set& accepted_changes)
{
	if (version > k_version)
		return false;
	m_object.reset(read_editor_adv_object(stream, source, object_version, accepted_changes).release());
	if (m_object.get() == NULL)
		return false;
	m_weight = get<i32>(stream);
	return true;
}

void t_obstacle_paint_brush_layer_entry::set_object(t_editor_adv_object const& object)
{
	m_object.reset(dynamic_cast<t_editor_adv_object*>(object.clone().release()));
}

bool t_obstacle_paint_brush_layer_entry::write(std::streambuf& stream) const
{
	if (!write_editor_adv_object(stream, *m_object))
		return false;
	put(stream, m_weight);
	return true;
}
