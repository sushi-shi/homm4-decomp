// A region of the screen as a list of rectangles that do not overlap.
#ifndef CLIP_LIST_H
#define CLIP_LIST_H

#include "counted_ptr.h"
#include "screen_rect.h"

#include <list>

// Keeps the nodes of cleared lists for the next ones.
class t_rect_list_cache;

class t_clip_list
{
public:
	t_clip_list();
	t_clip_list(t_screen_rect const& rect);
	t_clip_list(t_clip_list const& other);
	~t_clip_list();

	t_clip_list& operator=(t_clip_list const& other);
	t_clip_list& operator+=(t_screen_rect const& rect);
	t_clip_list& operator+=(t_clip_list const& other);
	t_clip_list& operator-=(t_screen_rect const& rect);
	t_clip_list& operator-=(t_clip_list const& other);
	bool         operator==(t_clip_list const& other) const;

	void                 clear();
	bool                 contains(t_screen_rect const& rect) const;
	bool                 empty() const;
	t_screen_rect const& get_extent() const;
	void                 intersect(t_screen_rect const& rect);
	void                 intersect(t_clip_list const& other);
	bool                 intersects(t_screen_rect const& rect) const;
	void                 merge_rectangles();
	void                 offset(t_screen_point const& distance);

protected:
	bool remove(t_screen_rect const& rect);
	bool remove(t_clip_list const& other);
	void update_extent();

	t_screen_rect                    m_extent;
	t_counted_ptr<t_rect_list_cache> m_free_rects;
	std::list<t_screen_rect>         m_rects;
};

inline bool t_clip_list::empty() const
{
	return m_rects.empty();
}

inline t_screen_rect const& t_clip_list::get_extent() const
{
	return m_extent;
}

t_clip_list intersection(t_clip_list const& list, t_screen_rect const& rect);

#endif
