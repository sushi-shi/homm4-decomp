// A region of the screen in which each rectangle knows the windows that show there.
#ifndef WINDOW_CLIP_LIST_H
#define WINDOW_CLIP_LIST_H

#include "clip_list.h"
#include "screen_rect.h"
#include "window_rect.h"

#include <list>

class t_window;

class t_window_clip_list
{
public:
	t_window_clip_list();
	t_window_clip_list(t_window_rect const& rect);

	t_window_clip_list& operator+=(t_window_rect const& rect);
	t_window_clip_list& operator+=(t_window_clip_list const& other);
	t_window_clip_list& operator-=(t_screen_rect const& rect);
	t_window_clip_list& operator-=(t_clip_list const& other);

	void                                     add(t_clip_list& list, t_window* window);
	std::list<t_window_rect>::iterator       begin();
	std::list<t_window_rect>::const_iterator begin() const;
	void                                     clear();
	bool                                     contains(t_screen_rect const& rect) const;
	bool                                     empty() const;
	std::list<t_window_rect>::iterator       end();
	std::list<t_window_rect>::const_iterator end() const;
	void                                     intersect(t_screen_rect const& rect);
	void                                     intersect(t_clip_list const& other);
	bool                                     intersects(t_screen_rect const& rect) const;
	void                                     merge_rectangles();
	void                                     offset(t_screen_point const& distance);

protected:
	bool remove(t_screen_rect const& rect);
	bool remove(t_clip_list const& other);
	void update_extent();

	t_screen_rect            m_extent;
	std::list<t_window_rect> m_rects;
}; // SIZE(t_window_clip_list, 0x1c)

inline std::list<t_window_rect>::iterator t_window_clip_list::begin()
{
	return m_rects.begin();
}

inline std::list<t_window_rect>::const_iterator t_window_clip_list::begin() const
{
	return m_rects.begin();
}

inline bool t_window_clip_list::empty() const
{
	return m_rects.empty();
}

inline std::list<t_window_rect>::iterator t_window_clip_list::end()
{
	return m_rects.end();
}

inline std::list<t_window_rect>::const_iterator t_window_clip_list::end() const
{
	return m_rects.end();
}

void subtract(t_clip_list& list, t_window_clip_list const& windows);

#endif
