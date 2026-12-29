// The brushes for obstacles that the user has made.
#ifndef OBSTACLE_PAINT_BRUSH_LIST_H
#define OBSTACLE_PAINT_BRUSH_LIST_H

#include <iosfwd>
#include <list>
#include <iterator>

#include "fixed_ints.h"
#include "obstacle_paint_brush.h"

class t_obstacle_paint_brush_list
{
public:
	typedef std::list<t_obstacle_paint_brush>           t_brush_list;
	typedef std::list<t_obstacle_paint_brush>::iterator iterator;

	t_obstacle_paint_brush_list();

	t_obstacle_paint_brush const& at(i32 index) const
	{
		return *std::next(m_brushes.begin(), index);
	}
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
	i32  size() const
	{
		return m_brushes.size();
	}
	void swap(t_obstacle_paint_brush_list& other);
	bool read(std::streambuf& stream, t_adv_object_source source, t_adv_object_type_change_set& accepted_changes);
	bool write(std::streambuf& stream) const;

private:
	t_brush_list m_brushes;
};

#endif
