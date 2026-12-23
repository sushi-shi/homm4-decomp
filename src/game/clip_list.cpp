#include "precompiled.h"

#include "clip_list.h"

#include "va.h"

// Clip lists are made and changed for every window that is painted. Their nodes are not freed but wait here for the
// next list.
class t_rect_list_cache : public t_counted_object
{
public:
	t_rect_list_cache();
	virtual ~t_rect_list_cache();

	void add_to_free_list(std::list<t_screen_rect>& list, std::list<t_screen_rect>::iterator& position);
	void clear_rect_list(std::list<t_screen_rect>& list);
	void push_back_use_free_list(std::list<t_screen_rect>& list, t_screen_rect const& rect);
	void push_front_use_free_list(std::list<t_screen_rect>& list, t_screen_rect const& rect);

private:
	std::list<t_screen_rect> m_free_rects;
};

static int const k_free_rect_count = 5000;
static int const k_max_free_rect_count = 10000;

inline void t_rect_list_cache::add_to_free_list(std::list<t_screen_rect>&           list,
                                                std::list<t_screen_rect>::iterator& position)
{
	m_free_rects.splice(m_free_rects.begin(), list, position);
}

inline void t_rect_list_cache::clear_rect_list(std::list<t_screen_rect>& list)
{
	if (list.size() != 0)
		m_free_rects.splice(m_free_rects.begin(), list, list.begin(), list.end());
}

inline void t_rect_list_cache::push_back_use_free_list(std::list<t_screen_rect>& list, t_screen_rect const& rect)
{
	if (m_free_rects.size() == 0)
		list.push_back(rect);
	else
	{
		std::list<t_screen_rect>::iterator position = m_free_rects.begin();

		*position = rect;
		list.splice(list.end(), m_free_rects, position);
	}
	if (m_free_rects.size() > k_max_free_rect_count)
	{
		m_free_rects.clear();
		m_free_rects.resize(k_free_rect_count);
	}
}

// Retail bug: while no rectangle is free the new one goes to the end of the list and not to its front.
inline void t_rect_list_cache::push_front_use_free_list(std::list<t_screen_rect>& list, t_screen_rect const& rect)
{
	if (m_free_rects.size() == 0)
		list.push_back(rect);
	else
	{
		std::list<t_screen_rect>::iterator position = m_free_rects.begin();

		*position = rect;
		list.splice(list.begin(), m_free_rects, position);
	}
	if (m_free_rects.size() > k_max_free_rect_count)
	{
		m_free_rects.clear();
		m_free_rects.resize(k_free_rect_count);
	}
}

inline bool rect_contains(t_screen_rect const& outer, t_screen_rect const& inner)
{
	if (outer.left >= inner.right || inner.left >= outer.right || outer.top >= inner.bottom
	    || inner.top >= outer.bottom)
		return false;
	return outer.left <= inner.left && outer.right >= inner.right && outer.top <= inner.top
	    && outer.bottom >= inner.bottom;
}

// Unlike intersect, this is also true for rectangles that only touch.
inline bool rect_overlap(t_screen_rect const& left, t_screen_rect const& right)
{
	return left.left <= right.right && right.left <= left.right && left.top <= right.bottom
	    && right.top <= left.bottom;
}

inline bool contains(t_screen_rect const& rect, t_clip_list const& list)
{
	return rect.contains(list.get_extent());
}

VA(0x005d11b0, 0xec)
t_counted_ptr<t_rect_list_cache> get_global_free_rect_list()
{
	DATA(0x00aa67a0)
	static t_counted_ptr<t_rect_list_cache> s_free_rect_list = new t_rect_list_cache;

	return s_free_rect_list;
}

t_rect_list_cache::t_rect_list_cache()
	: m_free_rects(k_free_rect_count)
{
}

VA(0x005d12d0, 0xcb)
t_rect_list_cache::~t_rect_list_cache()
{
	m_free_rects.clear();
}

VA(0x005d13a0, 0xbf)
t_clip_list::t_clip_list()
	: m_extent(0, 0, 0, 0)
{
	m_free_rects = get_global_free_rect_list();
}

VA(0x005d1460, 0x19e)
t_clip_list::t_clip_list(t_screen_rect const& rect)
{
	m_free_rects = get_global_free_rect_list();
	m_free_rects->push_back_use_free_list(m_rects, rect);
	m_extent = rect;
}

VA(0x005d1600, 0x1db)
t_clip_list::t_clip_list(t_clip_list const& other)
{
	m_free_rects = get_global_free_rect_list();
	clear();
	m_extent = other.m_extent;

	std::list<t_screen_rect>::const_iterator position;

	for (position = other.m_rects.begin(); position != other.m_rects.end(); position++)
		m_free_rects->push_back_use_free_list(m_rects, *position);
}

VA(0x005d1860, 0x1c8)
t_clip_list& t_clip_list::operator=(t_clip_list const& other)
{
	m_free_rects = get_global_free_rect_list();
	if (&other != this)
	{
		clear();
		m_extent = other.m_extent;

		std::list<t_screen_rect>::const_iterator position;

		for (position = other.m_rects.begin(); position != other.m_rects.end(); position++)
			m_free_rects->push_back_use_free_list(m_rects, *position);
	}
	return *this;
}

VA(0x005d1a30, 0xea)
t_clip_list::~t_clip_list()
{
	clear();
	m_free_rects = 0;
}

VA(0x005d1b20, 0x8c)
void t_clip_list::clear()
{
	m_extent = t_screen_rect(0, 0, 0, 0);
	m_free_rects->clear_rect_list(m_rects);
}

VA(0x005d1bb0, 0x248)
bool t_clip_list::contains(t_screen_rect const& rect) const
{
	if (!rect_contains(m_extent, rect))
		return false;

	t_clip_list uncovered(rect);

	uncovered -= *this;
	return uncovered.empty();
}

// Dead in retail (never called): whether any rectangle of the list overlaps or touches this one.
bool t_clip_list::intersects(t_screen_rect const& rect) const
{
	if (!rect_overlap(m_extent, rect))
		return false;

	std::list<t_screen_rect>::const_iterator position = m_rects.begin();

	while (position != m_rects.end())
	{
		if (rect_overlap(*position, rect))
			return true;
		position++;
	}
	return false;
}

VA(0x005d1f90, 0x6d)
void t_clip_list::offset(t_screen_point const& distance)
{
	std::list<t_screen_rect>::iterator position;

	for (position = m_rects.begin(); position != m_rects.end(); position++)
		*position += distance;
	m_extent += distance;
}

VA(0x005d2000, 0x98)
void t_clip_list::update_extent()
{
	if (m_rects.empty())
	{
		m_extent = t_screen_rect(0, 0, 0, 0);
		return;
	}

	std::list<t_screen_rect>::iterator position = m_rects.begin();

	m_extent = *position++;
	while (position != m_rects.end())
		m_extent = ::get_extent(m_extent, *position++);
}

VA(0x005d20a0, 0x334)
bool t_clip_list::remove(t_screen_rect const& rect)
{
	if (!rect_overlap(rect, m_extent))
		return false;
	if (rect_contains(rect, m_extent))
	{
		m_free_rects->clear_rect_list(m_rects);
		return true;
	}

	std::list<t_screen_rect>::iterator position = m_rects.begin();
	std::list<t_screen_rect>::iterator old_position;
	t_screen_rect                      old_rect;
	t_screen_rect                      overlap;
	t_screen_rect                      piece;
	bool                               result = false;

	while (position != m_rects.end())
	{
		if (!rect_overlap(rect, *position))
			position++;
		else
		{
			overlap = intersection(rect, *position);
			if (overlap.height() <= 0 || overlap.width() <= 0)
				position++;
			else
			{
				old_position = position;
				result = true;
				old_rect = *position++;
				m_free_rects->add_to_free_list(m_rects, old_position);

				// What is left of the old rectangle above, to the left, to the right and below.
				piece = old_rect;
				piece.bottom = overlap.top;
				if (piece.height() > 0)
					m_free_rects->push_front_use_free_list(m_rects, piece);
				piece.top = overlap.top;
				piece.bottom = overlap.bottom;
				piece.right = overlap.left;
				if (piece.width() > 0)
					m_free_rects->push_front_use_free_list(m_rects, piece);
				piece.left = overlap.right;
				piece.right = old_rect.right;
				if (piece.width() > 0)
					m_free_rects->push_front_use_free_list(m_rects, piece);
				piece = old_rect;
				piece.top = overlap.bottom;
				if (piece.height() > 0)
					m_free_rects->push_front_use_free_list(m_rects, piece);
			}
		}
	}
	return result;
}

VA(0x005d2510, 0xb3)
t_clip_list& t_clip_list::operator-=(t_screen_rect const& rect)
{
	if (remove(rect))
		update_extent();
	return *this;
}

bool t_clip_list::remove(t_clip_list const& other)
{
	if (!rect_overlap(m_extent, other.get_extent()))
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

VA(0x005d25d0, 0x120)
t_clip_list& t_clip_list::operator-=(t_clip_list const& other)
{
	if (remove(other))
	{
		merge_rectangles();
		update_extent();
	}
	return *this;
}

// Dead in retail (never called): whether both lists cover the same area, however it is divided.
bool t_clip_list::operator==(t_clip_list const& other) const
{
	if (m_extent != other.m_extent)
		return false;

	t_clip_list difference(*this);

	difference -= other;
	if (!difference.empty())
		return false;
	difference = other;
	difference -= *this;
	return difference.empty();
}

// Joins other rectangles to the first one while one of them has an edge in common with it.
//
// Evidence: the original called begin once more to change the first rectangle.
VA(0x005d26f0, 0x157)
void t_clip_list::merge_rectangles()
{
	if (m_rects.size() == 0)
		return;
	if (m_rects.front() == m_extent)
		return;

	std::list<t_screen_rect>::iterator position;
	t_screen_rect                      first;

	while (true)
	{
		position = m_rects.begin();
		first = *position++;
		while (position != m_rects.end())
		{
			if (first.left == (*position).left && first.right == (*position).right)
			{
				if (first.bottom == (*position).top)
				{
					(*begin()).bottom = (*position).bottom;
					break;
				}
				if (first.top == (*position).bottom)
				{
					(*begin()).top = (*position).top;
					break;
				}
			}
			if (first.top == (*position).top && first.bottom == (*position).bottom)
			{
				if (first.right == (*position).left)
				{
					(*begin()).right = (*position).right;
					break;
				}
				if (first.left == (*position).right)
				{
					(*begin()).left = (*position).left;
					break;
				}
			}
			position++;
		}
		if (position != m_rects.end())
			m_free_rects->add_to_free_list(m_rects, position);
		else
			break;
	}
}

VA(0x005d2850, 0x1d2)
t_clip_list& t_clip_list::operator+=(t_screen_rect const& rect)
{
	if (m_rects.empty())
	{
		m_extent = rect;
		m_free_rects->clear_rect_list(m_rects);
	}
	else
	{
		if (contains(rect))
			return *this;
		remove(rect);
		m_extent = ::get_extent(m_extent, rect);
	}
	m_free_rects->push_front_use_free_list(m_rects, rect);
	merge_rectangles();
	return *this;
}

VA(0x005d2a30, 0x2cc)
t_clip_list& t_clip_list::operator+=(t_clip_list const& other)
{
	if (other.empty())
		return *this;
	if (m_rects.empty())
	{
		*this = other;
		return *this;
	}
	if (m_rects.front() == m_extent && ::contains(m_extent, other))
		return *this;
	if (other.m_rects.front() == other.m_extent)
		return *this += *other.begin();

	remove(other);

	std::list<t_screen_rect>::const_iterator position;

	for (position = other.begin(); position != other.end(); position++)
		m_free_rects->push_front_use_free_list(m_rects, *position);
	m_extent = ::get_extent(m_extent, other.get_extent());
	merge_rectangles();
	return *this;
}

VA(0x005d2d00, 0x284)
void t_clip_list::intersect(t_screen_rect const& rect)
{
	if (rect_contains(rect, m_extent))
		return;
	if (!rect_overlap(m_extent, rect))
	{
		clear();
		return;
	}

	std::list<t_screen_rect>::iterator position = m_rects.begin();
	std::list<t_screen_rect>::iterator old_position;

	while (position != m_rects.end())
	{
		if (!rect_overlap(rect, *position))
		{
			old_position = position++;
			m_free_rects->add_to_free_list(m_rects, old_position);
		}
		else
		{
			*position = intersection(rect, *position);
			if ((*position).width() <= 0 || (*position).height() <= 0)
			{
				old_position = position++;
				m_free_rects->add_to_free_list(m_rects, old_position);
			}
			else
				position++;
		}
	}
	update_extent();
}

VA(0x005d2f90, 0x378)
void t_clip_list::intersect(t_clip_list const& other)
{
	if (m_rects.empty())
		return;
	if (other.empty() || !rect_overlap(m_extent, other.get_extent()))
	{
		clear();
		return;
	}
	if (m_rects.front() == m_extent && ::contains(m_extent, other))
	{
		*this = other;
		return;
	}
	if (other.m_rects.front() == other.m_extent)
	{
		intersect(*other.begin());
		return;
	}

	std::list<t_screen_rect>                 result;
	std::list<t_screen_rect>::const_iterator other_position;
	std::list<t_screen_rect>::iterator       position;
	t_screen_rect                            other_rect;
	t_screen_rect                            piece;

	for (other_position = other.begin(); other_position != other.end(); other_position++)
	{
		other_rect = *other_position;
		for (position = m_rects.begin(); position != m_rects.end(); position++)
		{
			if (rect_overlap(other_rect, *position) == true)
			{
				piece = intersection(other_rect, *position);
				if (piece.width() > 0 && piece.height() > 0)
					m_free_rects->push_back_use_free_list(result, piece);
			}
		}
	}
	m_rects = result;
	merge_rectangles();
	update_extent();
}

VA(0x005d3310, 0x2e7)
t_clip_list intersection(t_clip_list const& list, t_screen_rect const& rect)
{
	if (rect_contains(rect, list.m_extent))
		return list;

	t_clip_list result;

	if (!rect_overlap(list.m_extent, rect))
		return result;

	std::list<t_screen_rect>::const_iterator position = list.m_rects.begin();
	std::list<t_screen_rect>::const_iterator end = list.m_rects.end();

	for (; position != end; ++position)
	{
		if (rect_overlap(*position, rect) == true)
			list.m_free_rects->push_back_use_free_list(result.m_rects, intersection(*position, rect));
	}
	result.update_extent();
	return result;
}

// Dead in retail (never called): the same for a list that is already there.
void intersection_cached(t_clip_list& result, t_clip_list& list, t_screen_rect const& rect)
{
	result.clear();
	if (rect_contains(rect, list.m_extent))
	{
		std::list<t_screen_rect>::iterator position;

		for (position = list.m_rects.begin(); position != list.m_rects.end(); ++position)
			result.m_free_rects->push_back_use_free_list(result.m_rects, *position);
		return;
	}
	if (rect_overlap(rect, list.m_extent) == true)
	{
		std::list<t_screen_rect>::const_iterator position = list.m_rects.begin();
		std::list<t_screen_rect>::const_iterator end = list.m_rects.end();

		for (; position != end; ++position)
		{
			if (rect_overlap(*position, rect))
			{
				t_screen_rect overlap = intersection(*position, rect);

				list.m_free_rects->push_back_use_free_list(result.m_rects, overlap);
			}
		}
		result.update_extent();
	}
}
