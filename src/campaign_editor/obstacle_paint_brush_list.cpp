#include "stdafx.h"

#include "obstacle_paint_brush_list.h"

#include "editor_adv_object_io.h"
#include "streambuf_operators.h"

namespace
{
	u16 const k_version = 0;
}

t_obstacle_paint_brush_list g_obstacle_paint_brushes;

t_obstacle_paint_brush_list::t_obstacle_paint_brush_list()
{
}

void t_obstacle_paint_brush_list::erase(iterator position)
{
	m_brushes.erase(position);
}

void t_obstacle_paint_brush_list::push_back(t_obstacle_paint_brush const& brush)
{
	m_brushes.push_back(brush);
}

void t_obstacle_paint_brush_list::swap(t_obstacle_paint_brush_list& other)
{
	m_brushes.swap(other.m_brushes);
}

bool t_obstacle_paint_brush_list::read(std::streambuf& stream, t_adv_object_source source,
                                       t_adv_object_type_change_set& accepted_changes)
{
	if (get<u16>(stream) > k_version)
		return false;

	u16 brush_version = get<u16>(stream);
	u16 layer_version = get<u16>(stream);
	u16 entry_version = get<u16>(stream);
	i32            object_version = get<i32>(stream);
	i32            count = get<i32>(stream);

	m_brushes.clear();
	if (count < 0)
		return false;
	for (; count != 0; --count)
	{
		m_brushes.push_back(t_obstacle_paint_brush());
		if (!m_brushes.back().read(stream, brush_version, layer_version, entry_version, object_version, source,
                             accepted_changes))
		{
			m_brushes.clear();
			return false;
		}
	}
	return true;
}

// All versions stand in front, so the parts have none. The numbers are the bytes:
//
//   version of the list, brush, layer, entry   2 each
//   version of the objects                     4
//   count of the brushes                       4
//     +- brush: name, description, count of the layers 2
//          +- layer: extension 1, width 2, fill factor 1, count of the entries 4
//               +- entry: object, weight 4
bool t_obstacle_paint_brush_list::write(std::streambuf& stream) const
{
	put<u16>(stream, k_version);
	put<u16>(stream, t_obstacle_paint_brush::get_version());
	put<u16>(stream, t_obstacle_paint_brush_layer::get_version());
	put<u16>(stream, t_obstacle_paint_brush_layer_entry::get_version());
	put<i32>(stream, k_adv_object_version);
	put<i32>(stream, m_brushes.size());
	for (t_brush_list::const_iterator brush = m_brushes.begin(); brush != m_brushes.end(); ++brush)
	{
		if (!brush->write(stream))
			return false;
	}
	return true;
}
