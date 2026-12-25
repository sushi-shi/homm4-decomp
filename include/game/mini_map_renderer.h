// Draws a small picture of one level of the adventure map into a buffer that its client owns, with
// a frame around the part that the big view shows.
//
// Evidence: the debug map has the names. The order of the virtual functions is that of the
// tables in the executable.
#ifndef MINI_MAP_RENDERER_H
#define MINI_MAP_RENDERER_H

#include "abstract_bitmap.h"
#include "map_point_2d.h"
#include "owned_ptr.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "shared_ptr.h"
#include "uncopyable.h"
#include "vector_set.h"

class t_abstract_adventure_map;
class t_obstacle_brush_layer_map;

namespace mini_map_renderer_details
{
	class t_internal_map_data;
}

class t_mini_map_renderer_client
{
public:
	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size) = 0;
	virtual void                                             on_rect_dirtied(t_screen_rect const& rect);
	virtual void                                             on_view_level_changed(int level);
	virtual void                                             on_view_resized(t_screen_point const& size);

protected:
	~t_mini_map_renderer_client()
	{
	}
}; // SIZE(t_mini_map_renderer_client, 0x4)

class t_mini_map_renderer : private t_uncopyable
{
public:
	t_mini_map_renderer(t_mini_map_renderer_client& client, t_abstract_adventure_map const& adventure_map, int team);
	virtual ~t_mini_map_renderer();

	static void clear_obstacle_brush_layer_map(t_abstract_adventure_map const& adventure_map);
	static void on_adv_object_moved(t_abstract_adventure_map const& adventure_map, int object_id);
	static void on_adv_object_placed(t_abstract_adventure_map const& adventure_map, int object_id);
	static void on_moving_adv_object(t_abstract_adventure_map const& adventure_map, int object_id);
	static void on_removing_adv_object(t_abstract_adventure_map const& adventure_map, int object_id);
	static void on_terrain_changed(t_abstract_adventure_map const& adventure_map, int level,
	                               t_vector_set<t_map_point_2d> const& points);
	static void on_visibility_changed(t_abstract_adventure_map const& adventure_map, int team, int level,
	                                  t_vector_set<t_map_point_2d> const& points);
	static void refresh(t_abstract_adventure_map const& adventure_map);
	static void set_obstacle_brush_layer_map(t_abstract_adventure_map const&   adventure_map,
	                                         t_obstacle_brush_layer_map const& layer_map);

	t_abstract_adventure_map const& get_adventure_map() const;
	t_screen_rect                   get_tile_rect(t_map_point_2d const& point) const;
	int                             get_view_level() const;
	t_screen_point                  get_view_size() const;
	t_screen_rect const&            get_viewport_rect() const;
	t_screen_point                  mini_to_view(t_screen_point const& point) const;
	t_screen_rect                   mini_to_view(t_screen_rect const& rect) const;
	void                            resize(t_screen_point const& size);
	void                            set_team_view(int team);
	void                            set_view_level(int level);
	void                            set_viewport_rect(t_screen_rect const& rect);
	void                            update(t_screen_rect const& rect);
	t_screen_point                  view_to_mini(t_screen_point const& point) const;
	t_screen_rect                   view_to_mini(t_screen_rect const& rect) const;

protected:
	t_mini_map_renderer(t_abstract_adventure_map const& adventure_map, int team);

	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	virtual void                                             on_rect_dirtied(t_screen_rect const& rect);
	virtual void                                             on_view_level_changed(int level);
	virtual void                                             on_view_resized(t_screen_point const& size);

private:
	class t_impl;
	friend class t_impl;
	friend class mini_map_renderer_details::t_internal_map_data;

	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_mini_map_renderer, 0x8)

#endif
