#include "precompiled.h"

#include "window_clip_list.h"

#include "rect_list_cache.h"
#include "va.h"
#include "window.h"

inline t_window_rect::t_window_rect(t_screen_rect const& rect, t_window* window)
	: t_screen_rect(rect)
{
	windows.push_back(t_counted_ptr<t_window>(window));
}

inline t_clip_list::t_clip_list(std::list<t_window_rect>::const_iterator first,
                                std::list<t_window_rect>::const_iterator last)
{
	m_free_rects = get_global_free_rect_list();
	while (first != last)
	{
		m_free_rects->push_back_use_free_list(m_rects, *first);
		first++;
	}
	update_extent();
}

VA(0x008ce760, 0x34)
t_window_clip_list::t_window_clip_list()
	: m_extent(0, 0, 0, 0)
{
}

t_window_clip_list::t_window_clip_list(t_window_rect const& rect)
{
	m_rects.push_back(rect);
	m_extent = rect;
}

VA(0x008ce7a0, 0x59)
void t_window_clip_list::clear()
{
	m_extent = t_screen_rect(0, 0, 0, 0);
	m_rects.clear();
}

// Dead in retail (never called): whether the list covers the whole rectangle.
bool t_window_clip_list::contains(t_screen_rect const& rect) const
{
	if (!m_extent.contains(rect))
		return false;

	t_clip_list uncovered(rect);

	subtract(uncovered, *this);
	return uncovered.empty();
}

// Dead in retail (never called): whether any rectangle of the list overlaps this one.
bool t_window_clip_list::intersects(t_screen_rect const& rect) const
{
	if (!::intersect(m_extent, rect))
		return false;

	std::list<t_window_rect>::const_iterator position = m_rects.begin();

	while (position != m_rects.end())
	{
		if (::intersect(*position, rect))
			return true;
		position++;
	}
	return false;
}

// Dead in retail (never called): moves the whole region.
void t_window_clip_list::offset(t_screen_point const& distance)
{
	std::list<t_window_rect>::iterator position;

	for (position = m_rects.begin(); position != m_rects.end(); position++)
		*position += distance;
	m_extent += distance;
}

VA(0x008ce800, 0x98)
void t_window_clip_list::update_extent()
{
	if (m_rects.empty())
	{
		m_extent = t_screen_rect(0, 0, 0, 0);
		return;
	}

	std::list<t_window_rect>::iterator position = m_rects.begin();

	m_extent = *position++;
	while (position != m_rects.end())
		m_extent = get_extent(m_extent, *position++);
}

VA(0x008ce8a0, 0x317)
bool t_window_clip_list::remove(t_screen_rect const& rect)
{
	if (!::intersect(rect, m_extent))
		return false;
	if (rect.contains(m_extent))
	{
		m_rects.clear();
		return true;
	}

	std::list<t_window_rect>::iterator position = m_rects.begin();
	std::list<t_window_rect>::iterator old_position;
	t_screen_rect                      overlap;
	bool                               result = false;

	while (position != m_rects.end())
	{
		overlap = intersection(rect, *position);
		if (overlap.height() <= 0 || overlap.width() <= 0)
			position++;
		else
		{
			old_position = position;
			result = true;

			t_window_rect old_rect = *position++;

			m_rects.erase(old_position);

			// What is left of the old rectangle above, to the left, to the right and below.
			t_window_rect piece = old_rect;

			piece.bottom = overlap.top;
			if (piece.height() > 0)
				m_rects.push_front(piece);
			piece.top = overlap.top;
			piece.bottom = overlap.bottom;
			piece.right = overlap.left;
			if (piece.width() > 0)
				m_rects.push_front(piece);
			piece.left = overlap.right;
			piece.right = old_rect.right;
			if (piece.width() > 0)
				m_rects.push_front(piece);
			piece.left = old_rect.left;
			piece.top = overlap.bottom;
			piece.right = old_rect.right;
			piece.bottom = old_rect.bottom;
			if (piece.height() > 0)
				m_rects.push_front(piece);
		}
	}
	return result;
}

VA(0x008cec60, 0xb3)
t_window_clip_list& t_window_clip_list::operator-=(t_screen_rect const& rect)
{
	if (remove(rect))
		update_extent();
	return *this;
}

bool t_window_clip_list::remove(t_clip_list const& other)
{
	if (!::intersect(m_extent, other.get_extent()))
		return false;

	std::list<t_screen_rect>::const_iterator position;
	bool                                     result = false;

	for (position = other.begin(); position != other.end(); position++)
	{
		if (remove(*position))
		{
			result = true;
			if (m_rects.empty())
				return true;
		}
	}
	return result;
}

// Dead in retail (never called): takes a region away.
t_window_clip_list& t_window_clip_list::operator-=(t_clip_list const& other)
{
	if (remove(other))
	{
		merge_rectangles();
		update_extent();
	}
	return *this;
}

VA(0x008ced20, 0x1b0)
void subtract(t_clip_list& list, t_window_clip_list const& windows)
{
	t_clip_list other(windows.begin(), windows.end());

	list -= other;
}

// Joins other rectangles that show the same windows to the first one while one of them has
// an edge in common with it.
VA(0x008ceed0, 0x26a)
void t_window_clip_list::merge_rectangles()
{
	if (m_rects.size() == 0)
		return;
	if (m_rects.front() == m_extent)
		return;

	std::list<t_window_rect>::iterator position;

	while (true)
	{
		position = m_rects.begin();

		t_window_rect& first = *position++;

		while (position != m_rects.end())
		{
			if (first.left == (*position).left && first.right == (*position).right)
			{
				if (first.bottom == (*position).top && first.windows == (*position).windows)
				{
					(*begin()).bottom = (*position).bottom;
					break;
				}
				if (first.top == (*position).bottom && first.windows == (*position).windows)
				{
					(*begin()).top = (*position).top;
					break;
				}
			}
			if (first.top == (*position).top && first.bottom == (*position).bottom)
			{
				if (first.right == (*position).left && first.windows == (*position).windows)
				{
					(*begin()).right = (*position).right;
					break;
				}
				if (first.left == (*position).right && first.windows == (*position).windows)
				{
					(*begin()).left = (*position).left;
					break;
				}
			}
			position++;
		}
		if (position != m_rects.end())
			m_rects.erase(position);
		else
			break;
	}
}

VA(0x008cf140, 0x39b)
t_window_clip_list& t_window_clip_list::operator+=(t_window_rect const& rect)
{
	t_window_clip_list                 new_rects(rect);
	std::list<t_window_rect>::iterator position;
	bool                               overlapped = false;

	if (m_rects.empty())
	{
		m_extent = rect;
		m_rects.clear();
	}
	else
	{
		t_screen_rect overlap;

		if (::intersect(rect, m_extent))
		{
			for (position = m_rects.begin(); position != m_rects.end(); position++)
			{
				overlap = intersection(rect, *position);
				if (overlap.width() <= 0 || overlap.height() <= 0)
					continue;

				t_window_rect piece(overlap);

				piece.windows.insert(piece.windows.end(), rect.windows.begin(), rect.windows.end());
				piece.windows.insert(piece.windows.end(), position->windows.begin(), position->windows.end());
				new_rects.remove(overlap);
				new_rects.m_rects.push_back(piece);
			}
			remove(rect);
			overlapped = true;
		}
		m_extent = get_extent(m_extent, rect);
	}
	m_rects.insert(m_rects.begin(), new_rects.begin(), new_rects.end());
	if (overlapped)
		merge_rectangles();
	return *this;
}

// Dead in retail (never called): adds a region.
t_window_clip_list& t_window_clip_list::operator+=(t_window_clip_list const& other)
{
	if (other.empty())
		return *this;
	if (m_rects.empty())
	{
		*this = other;
		return *this;
	}

	std::list<t_window_rect>::const_iterator position;

	for (position = other.begin(); position != other.end(); position++)
		*this += *position;
	return *this;
}

VA(0x008cf500, 0x141)
void t_window_clip_list::add(t_clip_list& list, t_window* window)
{
	if (list.empty())
		return;

	std::list<t_screen_rect>::iterator position;

	for (position = list.begin(); position != list.end(); position++)
		*this += t_window_rect(*position, window);
}

VA(0x008cf650, 0x1f5)
void t_window_clip_list::intersect(t_screen_rect const& rect)
{
	if (rect.contains(m_extent))
		return;
	if (!::intersect(m_extent, rect))
	{
		clear();
		return;
	}

	std::list<t_window_rect>::iterator position = m_rects.begin();
	std::list<t_window_rect>::iterator old_position;
	t_screen_rect                      overlap;

	while (position != m_rects.end())
	{
		overlap = intersection(rect, *position);
		if (overlap.width() <= 0 || overlap.height() <= 0)
		{
			old_position = position++;
			m_rects.erase(old_position);
		}
		else
		{
			(*position).left = overlap.left;
			(*position).top = overlap.top;
			(*position).right = overlap.right;
			(*position).bottom = overlap.bottom;
			position++;
		}
	}
	update_extent();
}

VA(0x008cf850, 0x2f1)
void t_window_clip_list::intersect(t_clip_list const& other)
{
	if (m_rects.empty())
		return;
	if (other.empty() || !::intersect(m_extent, other.get_extent()))
	{
		clear();
		return;
	}
	if (*other.begin() == other.get_extent())
	{
		intersect(*other.begin());
		return;
	}

	std::list<t_window_rect>                 result;
	std::list<t_screen_rect>::const_iterator other_position;
	std::list<t_window_rect>::iterator       position;
	t_screen_rect                            other_rect;
	t_screen_rect                            overlap;

	for (other_position = other.begin(); other_position != other.end(); other_position++)
	{
		other_rect = *other_position;
		for (position = m_rects.begin(); position != m_rects.end(); position++)
		{
			overlap = intersection(other_rect, *position);
			if (overlap.width() > 0 && overlap.height() > 0)
			{
				t_window_rect piece(overlap);

				piece.windows = (*position).windows;
				result.push_back(piece);
			}
		}
	}
	m_rects = result;
	merge_rectangles();
	update_extent();
}
