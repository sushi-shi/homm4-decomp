// Draws the adventure map into a buffer that its client owns.
//
// Evidence: the debug map has the names. The order of the virtual functions is that of the tables in the executable. What
// t_map_renderer keeps besides its implementation is not known yet.
#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H

#include <vector>

#include "abstract_bitmap.h"
#include "owned_ptr.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "shared_ptr.h"

class t_abstract_adventure_map;

class t_map_renderer_client
{
public:
	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size) = 0;
	virtual void                                             on_rects_dirtied(std::vector<t_screen_rect> const& rects)
	{
	}
	virtual void on_view_moved(int level, t_screen_point const& old_pos, t_screen_point const& new_pos)
	{
	}

protected:
	~t_map_renderer_client()
	{
	}
};

class t_map_renderer
{
public:
	t_map_renderer(t_map_renderer_client& client, t_abstract_adventure_map const& adventure_map);
	virtual ~t_map_renderer();

	void           enable_animation(bool enable);
	int            get_team_view() const;
	int            get_view_level() const;
	t_screen_point get_view_pos() const;
	t_screen_point get_view_size() const;
	void           move_view(t_screen_point const& pos);
	void           move_view(t_screen_point const& pos, t_screen_point const& size);
	void           refresh();
	void           set_team_view(int team);
	void           set_view_level(int level);
	void           update(t_screen_rect const& rect);

protected:
	t_map_renderer(t_abstract_adventure_map const& adventure_map);

	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	virtual void                                             on_rects_dirtied(std::vector<t_screen_rect> const& rects);
	virtual void on_view_moved(int level, t_screen_point const& old_pos, t_screen_point const& new_pos);

private:
	class t_impl;
	friend class t_impl;

	t_owned_ptr<t_impl> m_impl;
};

#endif
