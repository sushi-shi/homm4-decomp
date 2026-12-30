// A region of the screen as a list of rectangles that do not overlap.
#ifndef CLIP_LIST_H
#define CLIP_LIST_H

#include "counted_ptr.h"
#include "screen_rect.h"
#include "window_rect.h"

#include <algorithm>
#include <list>

// Keeps the nodes of cleared lists for the next ones.
class t_rect_list_cache;

class t_clip_list
{
public:
	t_clip_list();
	t_clip_list(t_screen_rect const& rect);
	// Who uses it reads rect_list_cache.h.
	//
	// Evidence: the debug build has the constructor from pointers and the one from the iterators of
	// a list with equal code, both among the function templates.
	template <class t_iterator>
	t_clip_list(t_iterator first, t_iterator last)
	{
		m_free_rect_list = get_global_free_rect_list();
		while (first != last)
		{
			m_free_rect_list->push_back_use_free_list(m_rects, *first);
			first++;
		}
		update_extent();
	}
	t_clip_list(t_clip_list const& other);
	~t_clip_list();

	t_clip_list& operator=(t_clip_list const& other);
	t_clip_list& operator+=(t_screen_rect const& rect);
	t_clip_list& operator+=(t_clip_list const& other);
	t_clip_list& operator-=(t_screen_rect const& rect);
	t_clip_list& operator-=(t_clip_list const& other);
	bool         operator==(t_clip_list const& other) const;

	std::list<t_screen_rect>::iterator       begin();
	std::list<t_screen_rect>::const_iterator begin() const;
	void                                     clear();
	bool                                     contains(t_screen_rect const& rect) const;
	bool                                     empty() const;
	std::list<t_screen_rect>::iterator       end();
	std::list<t_screen_rect>::const_iterator end() const;
	t_screen_rect const&                     get_extent() const;
	void                                     intersect(t_screen_rect const& rect);
	void                                     intersect(t_clip_list const& other);
	bool                                     intersects(t_screen_rect const& rect) const;
	void                                     merge_rectangles();
	void                                     offset(t_screen_point const& distance);
	void                                     swap(t_clip_list& other);

protected:
	friend t_clip_list intersection(t_clip_list const& list, t_screen_rect const& rect);
	friend void        intersection_cached(t_clip_list& result, t_clip_list& list, t_screen_rect const& rect);

	bool remove(t_screen_rect const& rect);
	bool remove(t_clip_list const& other);
	void update_extent();

	t_screen_rect                    m_extent;
	t_counted_ptr<t_rect_list_cache> m_free_rect_list;
	std::list<t_screen_rect>         m_rects;
}; // SIZE(t_clip_list, 0x20)

inline std::list<t_screen_rect>::iterator t_clip_list::begin()
{
	return m_rects.begin();
}

inline std::list<t_screen_rect>::const_iterator t_clip_list::begin() const
{
	return m_rects.begin();
}

inline bool t_clip_list::empty() const
{
	return m_rects.empty();
}

inline std::list<t_screen_rect>::iterator t_clip_list::end()
{
	return m_rects.end();
}

inline std::list<t_screen_rect>::const_iterator t_clip_list::end() const
{
	return m_rects.end();
}

inline t_screen_rect const& t_clip_list::get_extent() const
{
	return m_extent;
}

inline void t_clip_list::swap(t_clip_list& other)
{
	std::swap(m_extent, other.m_extent);
	m_rects.swap(other.m_rects);
}

t_clip_list intersection(t_clip_list const& list, t_screen_rect const& rect);
void        intersection_cached(t_clip_list& result, t_clip_list& list, t_screen_rect const& rect);

#endif
