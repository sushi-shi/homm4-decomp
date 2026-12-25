// The rectangles that the clip lists do not need for now. Clip lists are made and changed for every
// window that is painted, so their nodes are not freed but wait here for the next list.
#ifndef RECT_LIST_CACHE_H
#define RECT_LIST_CACHE_H

#include "counted_object.h"
#include "counted_ptr.h"
#include "screen_rect.h"

#include <list>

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
}; // SIZE(t_rect_list_cache, 0x14)

int const k_free_rect_count = 5000;
int const k_max_free_rect_count = 10000;

// Retail bug: while no rectangle is free the new one goes to the end of the list
// and not to its front.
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

inline void t_rect_list_cache::clear_rect_list(std::list<t_screen_rect>& list)
{
	if (list.size() != 0)
		m_free_rects.splice(m_free_rects.begin(), list, list.begin(), list.end());
}

inline void t_rect_list_cache::add_to_free_list(std::list<t_screen_rect>&           list,
                                                std::list<t_screen_rect>::iterator& position)
{
	m_free_rects.splice(m_free_rects.begin(), list, position);
}

// The one cache, which all lists share.
t_counted_ptr<t_rect_list_cache> get_global_free_rect_list();

#endif
