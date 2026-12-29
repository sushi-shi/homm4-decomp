#include "stdafx.h"

#include "obstacle_paint_brush_layer_entry.h"

#include "streambuf_operators.h"

namespace
{
	unsigned short const k_version = 0;
}

VA(0x0060d360, 0x5b)
t_obstacle_paint_brush_layer_entry::t_obstacle_paint_brush_layer_entry(std::auto_ptr<t_editor_adv_object> object,
                                                                       int                                frequency)
	: m_object(object), m_frequency(frequency)
{
}

VA(0x0060d3c0, 0x12)
t_obstacle_paint_brush_layer_entry::t_obstacle_paint_brush_layer_entry(int frequency)
	: m_frequency(frequency)
{
}

VA(0x0060d3e0, 0x2e)
t_obstacle_paint_brush_layer_entry::t_obstacle_paint_brush_layer_entry(t_obstacle_paint_brush_layer_entry const& other)
	: m_object(copy_object(other)), m_frequency(other.m_frequency)
{
}

VA(0x0060d410, 0xaf)
std::auto_ptr<t_editor_adv_object>
t_obstacle_paint_brush_layer_entry::copy_object(t_obstacle_paint_brush_layer_entry const& entry)
{
	if (entry.m_object.get() == NULL)
		return std::auto_ptr<t_editor_adv_object>(NULL);
	return std::auto_ptr<t_editor_adv_object>(dynamic_cast<t_editor_adv_object*>(entry.m_object->clone().release()));
}

VA(0x0060d4c0, 0x52)
t_obstacle_paint_brush_layer_entry&
t_obstacle_paint_brush_layer_entry::operator=(t_obstacle_paint_brush_layer_entry const& other)
{
	m_object.swap(t_owned_ptr<t_editor_adv_object>(copy_object(other)));
	m_frequency = other.m_frequency;
	return *this;
}

VA(0x0060d520, 0x19)
t_obstacle_paint_brush_layer_entry::~t_obstacle_paint_brush_layer_entry()
{
}

// Evidence: in the executable this is one with that of the brush, 0x60a3b0.
unsigned short t_obstacle_paint_brush_layer_entry::get_version()
{
	return k_version;
}

VA(0x0060d540, 0x112)
bool t_obstacle_paint_brush_layer_entry::read(std::streambuf& stream, unsigned short version, int object_version,
                                              t_adv_object_source source, t_adv_object_type_change_set& accepted_changes)
{
	if (version > k_version)
		return false;
	m_object.reset(read_editor_adv_object(stream, source, object_version, accepted_changes).release());
	if (m_object.get() == NULL)
		return false;
	m_frequency = get<int>(stream);
	return true;
}

VA(0x0060d660, 0xa2)
void t_obstacle_paint_brush_layer_entry::set_object(t_editor_adv_object const& object)
{
	m_object.reset(dynamic_cast<t_editor_adv_object*>(object.clone().release()));
}

VA(0x0060d710, 0x54)
bool t_obstacle_paint_brush_layer_entry::write(std::streambuf& stream) const
{
	if (!write_editor_adv_object(stream, *m_object))
		return false;
	put(stream, m_frequency);
	return true;
}
