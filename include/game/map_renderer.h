// Draws the adventure map into a buffer that its client owns.
#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H

#include <map>
#include <vector>

#include "fixed_ints.h"
#include "abstract_adventure_map.h"
#include "abstract_bitmap.h"
#include "owned_ptr.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "shared_ptr.h"
#include "uncopyable.h"
#include "vector_set.h"

class t_abstract_adv_object;
struct t_level_map_point_2d;
struct t_map_point_2d;
class t_obstacle_brush_layer_map;
class t_visibility_point;

namespace map_renderer_details
{
	class t_internal_map_data;
}

class t_map_renderer_client
{
public:
	// The buffer that the renderer draws a view of this size into.
	virtual t_shared_ptr<t_abstract_bitmap<u16> > create_back_buffer(t_screen_point const& size) = 0;
	// The parts of the view that have to be drawn anew, with update.
	virtual void                                             on_rects_dirtied(std::vector<t_screen_rect> const& rects);
	virtual void on_view_moved(i32 level, t_screen_point const& pos, t_screen_point const& size);

protected:
	~t_map_renderer_client()
	{
	}
};

class t_map_renderer : private t_uncopyable
{
public:
	// Tells which objects the mouse shall not find.
	class t_abstract_exclude_func
	{
	public:
		virtual ~t_abstract_exclude_func()
		{
		}

		virtual bool operator()(i32 object_id) const = 0;
	};

	class t_exclude_nothing_func : public t_abstract_exclude_func
	{
	public:
		virtual bool operator()(i32 object_id) const
		{
			return false;
		}
	};

	// For any function or object that can be called with the number of an object.
	//
	// Never called: the campaign editor uses it.
	template <class t_function>
	class t_exclude_func_wrapper : public t_abstract_exclude_func
	{
	public:
		t_exclude_func_wrapper(t_function function)
			: m_function(function)
		{
		}

		virtual bool operator()(i32 object_id) const
		{
			return m_function(object_id);
		}

	private:
		t_function m_function;
	};

	t_map_renderer(t_map_renderer_client& client, t_abstract_adventure_map const& adventure_map);
	virtual ~t_map_renderer();

	// These tell all renderers of a map what has changed on it. The points are tiles.
	// height_changes has for each object that now stands at another height the new
	// height less the old one.
	static void clear_obstacle_brush_layer_map(t_abstract_adventure_map const& adventure_map);
	static void on_adv_object_moved(t_abstract_adventure_map const& adventure_map, i32 object_id);
	static void on_adv_object_moved(t_abstract_adventure_map const& adventure_map, i32 object_id, i32 level,
                                 t_vector_set<t_map_point_2d> const& points, std::map<i32, i32> const& height_changes);
	static void on_adv_object_placed(t_abstract_adventure_map const& adventure_map, i32 object_id);
	static void on_adv_object_placed(t_abstract_adventure_map const& adventure_map, i32 object_id, i32 level,
                                  t_vector_set<t_map_point_2d> const& points, std::map<i32, i32> const& height_changes);
	static void on_adv_object_removed(t_abstract_adventure_map const& adventure_map, t_abstract_adv_object const& object,
                                   t_level_map_point_2d const& point);
	static void on_moving_adv_object(t_abstract_adventure_map const& adventure_map, i32 object_id);
	// The points have a set for each level.
	static void on_multiple_adv_objects_placed(t_abstract_adventure_map const& adventure_map,
                                            t_vector_set<i32> const&        object_ids,
                                            std::vector<t_vector_set<t_map_point_2d> > const& points,
                                            std::map<i32, i32> const&                          height_changes);
	static void on_multiple_adv_objects_removed(t_abstract_adventure_map const& adventure_map);
	static void on_removing_adv_object(t_abstract_adventure_map const& adventure_map, i32 object_id);
	static void on_removing_multiple_adv_objects(t_abstract_adventure_map const& adventure_map,
                                              t_vector_set<i32> const&        object_ids);
	static void on_rock_terrain_changed(t_abstract_adventure_map const& adventure_map, i32 level,
                                     t_vector_set<t_map_point_2d> const& points, t_vector_set<i32> const& object_ids);
	static void on_terrain_changed(t_abstract_adventure_map const& adventure_map, i32 level,
                                t_vector_set<t_map_point_2d> const& points);
	static void on_terrain_changed(t_abstract_adventure_map const& adventure_map, i32 level,
                                t_vector_set<t_map_point_2d> const& points, std::map<i32, i32> const& height_changes);
	static void on_visibility_changed(t_abstract_adventure_map const& adventure_map, i32 team, i32 level,
                                   t_vector_set<t_visibility_point> const& visibility_points,
                                   t_vector_set<t_map_point_2d> const&     shroud_points);
	static void refresh(t_abstract_adventure_map const& adventure_map);
	static void set_obstacle_brush_layer_map(t_abstract_adventure_map const&   adventure_map,
                                          t_obstacle_brush_layer_map const& layer_map);

	// The object that is drawn at the point of the window, or k_no_object.
	i32 adv_object_hit_test(t_screen_point const& point) const;
	template <class t_function>
	i32 adv_object_hit_test(t_screen_point const& point, t_function is_excluded) const
	{
		return adv_object_hit_test_helper(point, t_exclude_func_wrapper<t_function>(is_excluded));
	}
	t_screen_point                  clamp_to_map(t_screen_point const& point) const;
	void                            enable_animation(bool enable);
	t_screen_rect                   get_adv_object_extent(i32 object_id) const;
	t_abstract_adventure_map const& get_adventure_map() const;
	t_map_point_2d                  get_map_point(t_screen_point const& point) const;
	i32                             get_team_view() const; // whose darkness is drawn; less than 0 shows everything
	bool                            get_view_grid() const;
	i32                             get_view_level() const;
	bool                            get_view_passability() const;
	t_screen_point                  get_view_pos() const;
	t_screen_point                  get_view_size() const;
	void                            move_view(t_screen_point const& pos);
	void                            move_view(t_screen_point const& pos, t_screen_point const& size);
	void                            refresh();
	void                            set_num_levels(i32 level_count);
	void                            set_team_view(i32 team);
	void                            set_view_grid(bool view_grid);
	void                            set_view_level(i32 level);
	void                            set_view_passability(bool view_passability);
	bool                            subtile_hit_test(t_screen_point const& point, t_map_point_2d& map_point) const;
	bool                            tile_hit_test(t_screen_point const& point, t_map_point_2d& map_point) const;
	// Draws what has to be drawn anew in the rectangle.
	void                            update(t_screen_rect const& rect);

protected:
	// For a class that is its own client and overrides the three functions below.
	t_map_renderer(t_abstract_adventure_map const& adventure_map);

	virtual t_shared_ptr<t_abstract_bitmap<u16> > create_back_buffer(t_screen_point const& size);
	virtual void                                             on_rects_dirtied(std::vector<t_screen_rect> const& rects);
	virtual void on_view_moved(i32 level, t_screen_point const& pos, t_screen_point const& size);

private:
	class t_impl;
	friend class t_impl;
	friend class map_renderer_details::t_internal_map_data;

	i32 adv_object_hit_test_helper(t_screen_point const& point, t_abstract_exclude_func const& is_excluded) const;

	t_owned_ptr<t_impl> m_impl;
};

// Ours, not proven: that this stands behind the class.
inline i32 t_map_renderer::adv_object_hit_test(t_screen_point const& point) const
{
	return adv_object_hit_test_helper(point, t_exclude_nothing_func());
}

#endif
