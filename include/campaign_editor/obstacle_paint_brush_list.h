// The brushes for obstacles that the user has made.
//
// Evidence: all names are ours. The unit stands between obstacle_brush_properties_dialog and
// obstacle_tool_options_dialog, behind the brush and its layers, where the alphabet puts it.
#ifndef OBSTACLE_PAINT_BRUSH_LIST_H
#define OBSTACLE_PAINT_BRUSH_LIST_H

#include <iosfwd>
#include <list>

#include "obstacle_paint_brush.h"

class t_obstacle_paint_brush_list
{
public:
	typedef std::list<t_obstacle_paint_brush>           t_brush_list;
	typedef std::list<t_obstacle_paint_brush>::iterator iterator;

	t_obstacle_paint_brush_list();

	iterator begin()
	{
		return m_brushes.begin();
	}
	iterator end()
	{
		return m_brushes.end();
	}
	void                    erase(iterator position);
	t_obstacle_paint_brush& front()
	{
		return m_brushes.front();
	}
	void push_back(t_obstacle_paint_brush const& brush);
	int  size() const
	{
		return m_brushes.size();
	}
	void swap(t_obstacle_paint_brush_list& other);
	bool read(std::streambuf& stream, t_adv_object_source source, t_adv_object_type_change_set& accepted_changes);
	bool write(std::streambuf& stream) const;

private:
	t_brush_list m_brushes;
}; // SIZE(t_obstacle_paint_brush_list, 0xc)

extern t_obstacle_paint_brush_list g_obstacle_paint_brushes;

#endif
