#include "stdafx.h"

#include <afxole.h>
#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <typeinfo>
#include <utility>
#include <vector>

#include "tile_size.h"
#include "map_window.h"

#include "adv_object_menu.h"
#include "constructor_failure.h"
#include "direction.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "editor_adv_object_subtype_getter.h"
#include "editor_campaign.h"
#include "editor_clipboard.h"
#include "editor_ownable_adv_object.h"
#include "editor_system_adv_object.h"
#include "enum_operators.h"
#include "expansion_version_visitor.h"
#include "footprint.h"
#include "idle_processor.h"
#include "isometric_map.h"
#include "main_frame.h"
#include "map_level.h"
#include "map_renderer.h"
#include "mfc_dc_state.h"
#include "mfc_dib_section.h"
#include "mfc_file_buffer.h"
#include "mfc_screen_rect.h"
#include "obstacle_brush_layer_map.h"
#include "obstacle_paint_brush.h"
#include "resource.h"
#include "shared_ptr.h"
#include "streambuf_operators.h"
#include "terrain_subtype.h"
#include "tile_height.h"
#include "vector_set.h"

namespace
{
	typedef t_vector_set<t_map_window*>                     t_window_set;
	typedef t_vector_set<t_map_window_static_state_viewer*> t_static_state_viewer_set;
	typedef t_vector_set<t_map_point_2d>                    t_point_set;
	typedef std::map<t_map_point_2d, int>                   t_height_map;

	double const k_e = 2.7182818;

	int const k_elevation_brush_sizes[] = {2, 4, 8, 16};

	// All windows with a map.
	t_window_set& get_windows()
	{
		static t_window_set windows;

		return windows;
	}

	t_static_state_viewer_set& get_static_state_viewers()
	{
		static t_static_state_viewer_set s_window_viewers;

		return s_window_viewers;
	}
}

namespace map_window_details
{
	// What is dragged over a window.
	class t_drop_target : public COleDropTarget
	{
	public:
		t_drop_target(t_map_window* window);

		virtual DROPEFFECT OnDragEnter(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
		virtual void       OnDragLeave(CWnd* pWnd);
		virtual DROPEFFECT OnDragOver(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
		virtual BOOL       OnDrop(CWnd* pWnd, COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point);

	private:
		t_map_window* m_window;
	}; // SIZE(t_drop_target, 0x38)

	// One map with all windows that show it.
	class t_internal_map_data : private t_campaign_doc_body_viewer
	{
	public:
		t_internal_map_data(t_campaign_doc_body& doc_body, int map_id);
		~t_internal_map_data();

		int                                 add_window(t_map_window* window);
		std::auto_ptr<t_level_map_point_2d> remove_drop_pos()
		{
			return m_drop_pos.release();
		}
		void refresh();
		int  remove_window(t_map_window* window);
		void set_drop_pos(std::auto_ptr<t_level_map_point_2d> pos);
		void update_obstacle_brush_layer_map();

		virtual void on_adv_object_moved(int map_id, int object_id);
		virtual void on_adv_object_moved(int map_id, int object_id, int level, t_vector_set<t_map_point_2d> const& points,
		                                 std::map<int, int> const& height_changes);
		virtual void on_adv_object_placed(int map_id, int object_id);
		virtual void on_adv_object_placed(int map_id, int object_id, int level, t_vector_set<t_map_point_2d> const& points,
		                                  std::map<int, int> const& height_changes);
		virtual void on_adv_object_removed(int map_id, t_editor_adv_object const& object, t_level_map_point_2d const& pos);
		virtual void on_moving_adv_object(int map_id, int object_id);
		virtual void on_multiple_adv_objects_placed(int map_id, t_vector_set<int> const& object_ids,
		                                            std::vector<t_vector_set<t_map_point_2d> > const& points,
		                                            std::map<int, int> const&                         height_changes);
		virtual void on_multiple_adv_objects_removed(int map_id);
		virtual void on_num_levels_changed(int map_id);
		virtual void on_obstacle_area_changed(int map_id);
		virtual void on_redo();
		virtual void on_removing_adv_object(int map_id, int object_id);
		virtual void on_removing_multiple_adv_objects(int map_id, t_vector_set<int> const& object_ids);
		virtual void on_rock_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points,
		                                     t_vector_set<int> const& object_ids);
		virtual void on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points);
		virtual void on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points,
		                                std::map<int, int> const& height_changes);
		virtual void on_undo();

	private:
		void deselect_object(int object_id);
		void on_undo_or_redo();

		t_campaign_doc_body&              m_doc_body;
		int                               m_map_id;
		t_editor_adventure_map const&     m_adventure_map;
		t_window_set                      m_windows;
		t_owned_ptr<t_level_map_point_2d> m_drop_pos; // where an object of the map was dropped again
	}; // SIZE(t_internal_map_data, 0x24)
}

namespace
{
	// What is dragged, and the point of the image where the mouse holds it.
	struct t_drag_data
	{
		t_drag_data()
			: source_map(NULL)
		{
		}

		t_owned_ptr<t_editor_adv_object> object;
		t_editor_adventure_map const*    source_map; // null if it comes from another program or from a palette
		t_screen_point                   offset;
	}; // SIZE(t_drag_data, 0x10)

	// The names are ours.
	int const k_no_stamp = -1;    // no change has touched the corner yet
	int const k_not_in_heap = -1; // as an index of a heap

	// A corner of a tile while the ground is changed. The values count only for the change that the
	// two stamps name, so a new change does not have to clear the whole map.
	struct t_cell
	{
		t_cell()
			: stamp(k_no_stamp)
		{
		}

		int    stamp;
		int    change_stamp;
		int    original_height;
		int    height;
		int    new_height;
		int    minimum;
		int    maximum;
		double distance;   // from the center of the change
		int    heap_index; // k_not_in_heap if it is in none
		bool   is_open;    // its height is not final
	}; // SIZE(t_cell, 0x30)

	typedef t_isometric_vertex_map<t_cell> t_cell_map;

	inline int absolute_value(int value)
	{
		return value < 0 ? -value : value;
	}

	struct t_map_key
	{
		t_map_key(t_campaign_doc_body& doc_body, int map_id)
			: m_doc_body(&doc_body), m_map_id(map_id)
		{
		}

		t_campaign_doc_body* m_doc_body;
		int                  m_map_id;
	}; // SIZE(t_map_key, 0x8)

	struct t_map_key_less
	{
		bool operator()(t_map_key const& left, t_map_key const& right) const
		{
			return left.m_doc_body < right.m_doc_body
			       || (!(right.m_doc_body < left.m_doc_body) && left.m_map_id < right.m_map_id);
		}
	};

	typedef std::map<t_map_key, t_shared_ptr<map_window_details::t_internal_map_data>, t_map_key_less> t_internal_map_list;

	// Evidence: the list guard at 0x85a789 immediately follows the guard of get_brush_size.
	// With inline linkage both guards have common storage. VC6 then loads the list head
	// before the result of find in the window constructor at 0x5e5e8a.
	inline t_internal_map_list& get_internal_map_list()
	{
		static t_internal_map_list list;

		return list;
	}
}

class t_map_window::t_impl : public t_idle_processor, public t_map_renderer_client
{
public:
	t_impl(t_map_window& window, t_campaign_doc_body& doc_body, int map_id, t_map_window_client& client, int minimized_count);
	virtual ~t_impl();

	void                          begin_elevation_drag(t_screen_point const& point);
	bool                          can_paste() const;
	void                          center_on_object(int const& object_id);
	void                          drag_elevation(int y);
	void                          draw_brush(CDC& dc) const;
	void                          draw_brush(CDC& dc, t_screen_rect const& clip) const;
	void                          draw_selection(CDC& dc) const;
	int                           find_best_height(t_editor_adventure_map const& adventure_map, t_editor_adv_object const& object,
	                                               t_level_map_point_2d const& pos);
	std::map<t_map_point_2d, int> get_height_changes(t_editor_adventure_map const& adventure_map, t_editor_adv_object const& object,
	                                                 t_level_map_point_2d const& pos, int height);
	void                          hide_brush();
	void                          move_brush(t_map_point_2d const& pos);
	void                          move_object(int object_id, t_map_point_2d const& pos);
	void                          on_adv_object_moved(int object_id);
	DROPEFFECT                    on_drag_enter(COleDataObject* data_object, DWORD key_state, CPoint point);
	void                          on_drag_leave();
	DROPEFFECT                    on_drag_over(COleDataObject* data_object, DWORD key_state, CPoint point);
	bool                          on_drop(COleDataObject* data_object, DROPEFFECT effect, CPoint point);
	void                          on_mode_changed(t_map_window_mode old_mode, t_map_window_mode new_mode);
	void                          on_moving_adv_object(int object_id);
	void                          on_removing_adv_object(int object_id);
	void                          on_undo_or_redo();
	void                          paint();
	void                          paste(bool at_mouse, CPoint point);
	int                           place_object(std::auto_ptr<t_editor_adv_object> object, t_map_point_2d const& pos);
	void                          scroll();
	void                          scroll_to(t_screen_point const& pos);
	void                          select_object(int object_id);
	void                          set_tool_tip_object(int object_id);
	void                          show_brush();

	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	virtual void                                             on_idle();
	virtual void                                             on_rects_dirtied(std::vector<t_screen_rect> const& rects);
	virtual void on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size);

	void           clear_tool_tip();
	int            compute_height_change(t_editor_adventure_map const& adventure_map, t_editor_adv_object const& object,
	                                     t_level_map_point_2d const& pos, int height);
	t_map_point_2d get_brush_pos(t_screen_point const& point) const;
	t_cell&        get_cell(t_editor_adventure_map const& adventure_map, t_level_map_point_2d const& point);
	t_map_point_2d get_drag_pos(t_screen_point const& point) const;
	t_screen_point get_drag_screen_pos(t_map_point_2d const& pos) const;
	DROPEFFECT     get_drop_effect(DWORD key_state) const;
	t_cell&        get_elevation_cell(t_map_point_2d const& point);
	t_screen_rect  get_drag_rect(t_map_point_2d const& pos) const;
	void           end_elevation_drag();
	int            get_object_at(t_screen_point const& point) const;
	void           on_mouse_entered();
	void           on_mouse_left();

	t_map_window&                                    m_window;
	t_campaign_doc_body&                             m_doc_body;
	int                                              m_map_id;
	t_editor_adventure_map const&                    m_adventure_map;
	t_map_window_client&                             m_client;
	int                                              m_minimized_count;
	t_internal_map_list::iterator                    m_map_data; // of the map, with the other windows that show it
	t_owned_ptr<t_map_renderer>                      m_renderer;
	t_shared_ptr<t_mfc_dib_section<unsigned short> > m_back_buffer;
	t_owned_ptr<map_window_details::t_drop_target>   m_drop_target;
	t_screen_point                                   m_scroll_step;
	t_screen_point                                   m_last_mouse_pos;
	bool                                             m_is_mouse_inside;
	bool                                             m_is_brush_shown;
	t_map_point_2d                                   m_brush_pos;
	bool                                             m_is_dragging; // the mouse with a tool in use
	t_owned_ptr<t_drag_data>                         m_drag_data;   // what another window drags over this one
	t_map_point_2d                                   m_drag_pos;
	int                                              m_selected_object_id;
	int                                              m_stamp;        // of the values in the cells
	int                                              m_change_stamp; // of their new heights
	t_map_point_2d                                   m_elevation_center;
	int                                              m_elevation_start_y;
	int                                              m_height_change;
	t_cell_map                                       m_cells;
	t_owned_ptr<CToolTipCtrl>                        m_tool_tip;
	int                                              m_tool_tip_object_id;
	bool                                             m_is_mouse_on_map;
	t_map_point_2d                                   m_mouse_tile;
}; // SIZE(t_map_window::t_impl, 0xd8)

inline void t_map_window::t_impl::on_removing_adv_object(int object_id)
{
	if (m_selected_object_id == object_id)
		select_object(k_no_object);
}

inline void t_map_window::t_impl::on_undo_or_redo()
{
	m_selected_object_id = k_no_object;

	int num_levels = m_renderer->get_adventure_map().get_num_levels();

	if (m_renderer->get_view_level() >= num_levels)
	{
		int level = m_renderer->get_view_level();

		if (level >= num_levels)
			level = num_levels - 1;
		m_renderer->set_view_level(level);
	}
	m_renderer->set_num_levels(num_levels);
}

map_window_details::t_drop_target::t_drop_target(t_map_window* window)
	: m_window(window)
{
	Register(window);
}

VA(0x005e4330, 0x22)
DROPEFFECT map_window_details::t_drop_target::OnDragEnter(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	return m_window->m_impl->on_drag_enter(pDataObject, dwKeyState, point);
}

VA(0x005e4360, 0xd3)
void map_window_details::t_drop_target::OnDragLeave(CWnd* pWnd)
{
	m_window->m_impl->on_drag_leave();
}

VA(0x005e4440, 0x22)
DROPEFFECT map_window_details::t_drop_target::OnDragOver(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	return m_window->m_impl->on_drag_over(pDataObject, dwKeyState, point);
}

VA(0x005e4470, 0x27)
BOOL map_window_details::t_drop_target::OnDrop(CWnd* pWnd, COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point)
{
	return m_window->m_impl->on_drop(pDataObject, dropEffect, point);
}

inline map_window_details::t_internal_map_data::t_internal_map_data(t_campaign_doc_body& doc_body, int map_id)
	: m_doc_body(doc_body),
	  m_map_id(map_id),
	  m_adventure_map(doc_body.get_campaign().get_map(map_id))
{
	m_doc_body.add_viewer(*this);
}

VA(0x005e44a0, 0x6e)
map_window_details::t_internal_map_data::~t_internal_map_data()
{
	m_doc_body.remove_viewer(*this);
}

inline int map_window_details::t_internal_map_data::add_window(t_map_window* window)
{
	m_windows.insert(window);
	return m_windows.size();
}

inline int map_window_details::t_internal_map_data::remove_window(t_map_window* window)
{
	m_windows.erase(window);
	return m_windows.size();
}

VA(0x005e4510, 0x1a)
void map_window_details::t_internal_map_data::on_adv_object_moved(int map_id, int object_id)
{
	if (map_id == m_map_id)
		t_map_renderer::on_adv_object_moved(m_adventure_map, object_id);
}

VA(0x005e4530, 0x4f)
void map_window_details::t_internal_map_data::on_adv_object_moved(int map_id, int object_id, int level, t_vector_set<t_map_point_2d> const& points, std::map<int, int> const& height_changes)
{
	if (map_id == m_map_id)
	{
		t_window_set::const_iterator end = m_windows.end();
		t_window_set::const_iterator window;

		for (window = m_windows.begin(); window != end; ++window)
			(*window)->m_impl->on_adv_object_moved(object_id);
		t_map_renderer::on_adv_object_moved(m_adventure_map, object_id, level, points, height_changes);
	}
}

VA(0x005e4580, 0x1a)
void map_window_details::t_internal_map_data::on_adv_object_placed(int map_id, int object_id)
{
	if (map_id == m_map_id)
		t_map_renderer::on_adv_object_placed(m_adventure_map, object_id);
}

VA(0x005e45a0, 0x29)
void map_window_details::t_internal_map_data::on_adv_object_placed(int map_id, int object_id, int level, t_vector_set<t_map_point_2d> const& points, std::map<int, int> const& height_changes)
{
	if (map_id == m_map_id)
		t_map_renderer::on_adv_object_placed(m_adventure_map, object_id, level, points, height_changes);
}

VA(0x005e45d0, 0x3f)
void map_window_details::t_internal_map_data::on_adv_object_removed(int map_id, t_editor_adv_object const& object, t_level_map_point_2d const& pos)
{
	if (map_id == m_map_id)
		t_map_renderer::on_adv_object_removed(m_adventure_map, object, pos);
}

VA(0x005e4610, 0x40)
void map_window_details::t_internal_map_data::on_moving_adv_object(int map_id, int object_id)
{
	if (map_id == m_map_id)
	{
		t_window_set::const_iterator end = m_windows.end();
		t_window_set::const_iterator window;

		for (window = m_windows.begin(); window != end; ++window)
			(*window)->m_impl->on_moving_adv_object(object_id);
		t_map_renderer::on_moving_adv_object(m_adventure_map, object_id);
	}
}

VA(0x005e4650, 0x24)
void map_window_details::t_internal_map_data::on_multiple_adv_objects_placed(int map_id, t_vector_set<int> const& object_ids, std::vector<t_vector_set<t_map_point_2d> > const& points, std::map<int, int> const& height_changes)
{
	if (map_id == m_map_id)
		t_map_renderer::on_multiple_adv_objects_placed(m_adventure_map, object_ids, points, height_changes);
}

VA(0x005e4680, 0x16)
void map_window_details::t_internal_map_data::on_multiple_adv_objects_removed(int map_id)
{
	if (map_id == m_map_id)
		t_map_renderer::on_multiple_adv_objects_removed(m_adventure_map);
}

VA(0x005e46a0, 0x13)
void map_window_details::t_internal_map_data::on_num_levels_changed(int map_id)
{
	if (map_id == m_map_id)
		update_obstacle_brush_layer_map();
}

void map_window_details::t_internal_map_data::on_obstacle_area_changed(int map_id)
{
	if (map_id == m_map_id)
		update_obstacle_brush_layer_map();
}

VA(0x005e46c0, 0x7f)
void map_window_details::t_internal_map_data::on_redo()
{
	on_undo_or_redo();
}

inline void map_window_details::t_internal_map_data::deselect_object(int object_id)
{
	t_window_set::const_iterator end = m_windows.end();
	t_window_set::const_iterator window;

	for (window = m_windows.begin(); window != end; ++window)
		(*window)->m_impl->on_removing_adv_object(object_id);
}

VA(0x005e4740, 0x46)
void map_window_details::t_internal_map_data::on_removing_adv_object(int map_id, int object_id)
{
	if (map_id == m_map_id)
	{
		deselect_object(object_id);
		t_map_renderer::on_removing_adv_object(m_adventure_map, object_id);
	}
}

VA(0x005e4790, 0x6e)
void map_window_details::t_internal_map_data::on_removing_multiple_adv_objects(int map_id, t_vector_set<int> const& object_ids)
{
	if (map_id == m_map_id)
	{
		t_vector_set<int>::const_iterator end = object_ids.end();
		t_vector_set<int>::const_iterator object_id;

		for (object_id = object_ids.begin(); object_id != end; ++object_id)
			deselect_object(*object_id);
		t_map_renderer::on_removing_multiple_adv_objects(m_adventure_map, object_ids);
	}
}

VA(0x005e4800, 0x24)
void map_window_details::t_internal_map_data::on_rock_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points, t_vector_set<int> const& object_ids)
{
	if (map_id == m_map_id)
		t_map_renderer::on_rock_terrain_changed(m_adventure_map, level, points, object_ids);
}

VA(0x005e4830, 0x1f)
void map_window_details::t_internal_map_data::on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points)
{
	if (map_id == m_map_id)
		t_map_renderer::on_terrain_changed(m_adventure_map, level, points);
}

VA(0x005e4850, 0x24)
void map_window_details::t_internal_map_data::on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points, std::map<int, int> const& height_changes)
{
	if (map_id == m_map_id)
		t_map_renderer::on_terrain_changed(m_adventure_map, level, points, height_changes);
}

void map_window_details::t_internal_map_data::on_undo()
{
	on_undo_or_redo();
}

inline void map_window_details::t_internal_map_data::refresh()
{
	update_obstacle_brush_layer_map();
	t_map_renderer::refresh(m_adventure_map);
}

void map_window_details::t_internal_map_data::on_undo_or_redo()
{
	t_window_set::const_iterator end = m_windows.end();
	t_window_set::const_iterator window;

	for (window = m_windows.begin(); window != end; ++window)
		(*window)->m_impl->on_undo_or_redo();
	refresh();
}

namespace
{
	double const k_tile_side = k_adventure_tile_width / sqrt(2.0);
	double const k_max_slope = 16.0 / k_tile_side;
	// How much higher one corner of a tile may be than the next, and than the one across.
	//
	//            top
	//           /   \          from left to top, or along any other edge:     16
	//       left --- right     from left to right, or from top to bottom:     22
	//           \   /
	//           bottom
	//
	// The slope is the same. An edge is 45 long and the way across 64.
	int const k_max_side_rise = static_cast<int>(k_tile_side * k_max_slope);
	int const k_max_opposite_rise = static_cast<int>(k_max_slope * k_adventure_tile_width);

	int const k_scroll_step = 32;

	// The tool and its options, for all windows.
	t_terrain_type                s_terrain_type = k_terrain_grass;
	t_map_window_mode             s_mode = k_map_window_terrain;
	int                           s_elevation_brush_size = 2;
	int                           s_max_elevation_distance = 2;
	bool                          s_enable_animation = true;
	t_player_color                s_player = k_player_gray;
	int                           s_brush_size;
	UINT                          s_adv_object_clipboard_format = 0;
	int                           s_terrain_subtype = k_grass_dry;
	t_road_type                   s_road_type = k_road_none;
	t_rock_terrain_type           s_rock_terrain_type = k_rock_none;
	t_obstacle_paint_brush const* s_obstacle_brush = NULL;
	bool                          s_obstacle_brush_erases = false;
}

namespace
{
	class t_incorrect_type_name
	{
	};

	// What is dragged, in the order of the bytes. Behind the object each kind of window has a part
	// of its own:
	//
	//   map window              object | name of t_map_window | point | process | map
	//   palette                 object | name of t_adv_object_palette | process | palette
	//   layer of a brush        object | name of t_obstacle_paint_brush_layer | process | layer
	//   list of the models      object
	//
	// The last part is a pointer, so it only counts in the process that wrote it. A map window that
	// finds another name than its own holds the object in the middle.
	VA(0x005e4900, 0x1ba)
	bool write(std::streambuf& stream, t_drag_data const& data)
	{
		if (!write_editor_adv_object(stream, *data.object))
			return false;
		try
		{
			stream << std::string(typeid(t_map_window).name());
			put(stream, data.offset);
			put(stream, GetCurrentProcessId());
			put(stream, data.source_map);
		}
		catch (t_streambuf_write_failure const&)
		{
			return false;
		}
		return true;
	}

	// Null if it is no object, or if one of the additions to the game that it needs is not there.
	// The palettes write the same without the part for a map.
	VA(0x005e4ac0, 0x345)
	std::auto_ptr<t_drag_data> read(std::streambuf& stream)
	{
		std::auto_ptr<t_drag_data> result(new t_drag_data);

		try
		{
			result->object = read_editor_adv_object(stream, k_adv_object_source_drag, k_adv_object_version);
			if (result->object.get() == NULL)
				throw t_streambuf_read_failure();

			t_expansion_version_visitor visitor;

			if (!visitor.is_supported(*result->object))
				return std::auto_ptr<t_drag_data>(NULL);
			try
			{
				std::string name;

				try
				{
					stream >> name;
				}
				catch (t_streambuf_read_failure const&)
				{
					throw t_incorrect_type_name();
				}
				if (name != typeid(t_map_window).name())
					throw t_incorrect_type_name();
				result->offset = get<t_screen_point>(stream);
				if (get<DWORD>(stream) == GetCurrentProcessId())
					result->source_map = get<t_editor_adventure_map const*>(stream);
			}
			catch (t_incorrect_type_name const&)
			{
				t_screen_rect rect = result->object->get_rect();

				result->offset = t_screen_point(rect.left + rect.right, rect.top + rect.bottom) / 2;
			}
		}
		catch (t_streambuf_read_failure const&)
		{
			return std::auto_ptr<t_drag_data>(NULL);
		}
		if (result->source_map == NULL)
		{
			t_editor_ownable_adv_object* ownable = dynamic_cast<t_editor_ownable_adv_object*>(result->object.get());

			if (ownable != NULL && ownable->get_owner() != s_player)
				ownable->set_owner(s_player);
		}
		return result;
	}

	// Writes the object only when a window asks for it.
	class t_adv_object_data_source : public COleDataSource
	{
	public:
		t_adv_object_data_source(std::auto_ptr<t_drag_data> data);

	protected:
		virtual BOOL OnRenderFileData(LPFORMATETC lpFormatEtc, CFile* pFile);

	private:
		t_owned_ptr<t_drag_data> m_data;
	}; // SIZE(t_adv_object_data_source, 0x34)

	VA(0x005e4e10, 0x83)
	t_adv_object_data_source::t_adv_object_data_source(std::auto_ptr<t_drag_data> data)
		: m_data(data)
	{
		DelayRenderFileData(s_adv_object_clipboard_format);
	}

	VA(0x005e4f30, 0x7f)
	BOOL t_adv_object_data_source::OnRenderFileData(LPFORMATETC lpFormatEtc, CFile* pFile)
	{
		t_mfc_file_buffer buffer(*pFile);

		return write(buffer, *m_data) && buffer.pubsync() != -1;
	}

	// The outline of a tile whose upper left corner on the screen is given.
	//
	// Only its outline is drawn: of each column the first and the last pixel (o), and nothing of
	// what is between them (.). A corner with a height stands that much higher than here:
	//
	//          +0              +32              +64
	//    pos +0 +---------------o---------------+    top
	//           |       o       .       o       |
	//       +16 o       .       .       .       o    left and right
	//           |       o       .       o       |
	//       +32 +---------------o---------------+    bottom
	VA(0x005e4fb0, 0x16f)
	void draw_tile(CDC& dc, t_screen_point const& pos, t_screen_rect const& clip, t_quad<int> const& heights)
	{
		int left_y = pos.y - heights.left + k_adventure_tile_height / 2;
		int top_y = pos.y - heights.top;
		int right_y = pos.y - heights.right + k_adventure_tile_height / 2;
		int bottom_y = pos.y - heights.bottom + k_adventure_tile_height;
		int start = clip.left - pos.x;

		if (start < 0)
			start = 0;

		int end = clip.right - pos.x;

		if (end > k_adventure_tile_width)
			end = k_adventure_tile_width;
		for (int x = start; x < end; x++)
		{
			int upper_y;
			int lower_y;

			if (x < k_adventure_tile_width / 2)
			{
				upper_y = (left_y - top_y) * (k_adventure_tile_width / 2 - 1 - x) / (k_adventure_tile_width / 2) + top_y;
				lower_y = (bottom_y - left_y) * x / (k_adventure_tile_width / 2) + left_y;
			}
			else
			{
				upper_y = (right_y - top_y) * (x - k_adventure_tile_width / 2) / (k_adventure_tile_width / 2) + top_y;
				lower_y = (bottom_y - right_y) * (k_adventure_tile_width - 1 - x) / (k_adventure_tile_width / 2) + right_y;
			}

			int screen_x = pos.x + x;

			dc.MoveTo(CPoint(screen_x, upper_y));
			if (lower_y - upper_y > 1)
			{
				dc.LineTo(screen_x, upper_y + 1);
				dc.MoveTo(CPoint(screen_x, lower_y - 1));
			}
			dc.LineTo(screen_x, lower_y);
		}
	}

	// How much of a change of the height arrives at a corner, by its distance from the center.
	//
	// The table has one bell for all brushes. The corners of a small brush take longer steps in it:
	//
	//   place in the table           0       4       8      12      16
	//   weight                       1     0.61    0.14    0.01     0
	//   corners from the center
	//     brush 0                    0               1               2
	//     brush 1                    0       1       2       3       4
	//     brush 2                    0       2       4       6       8
	//     brush 3                    0       4       8      12      16
	VA(0x005e5120, 0xbf)
	double get_gauss_weight(int brush_size, t_map_point_2d const& offset)
	{
		int const     k_table_size = 17;
		static double weights[k_table_size][k_table_size];
		static bool   is_empty = true;

		if (is_empty)
		{
			t_map_point_2d point;

			for (point.column = 0; point.column < k_table_size; ++point.column)
			{
				for (point.row = 0; point.row < k_table_size; ++point.row)
				{
					double deviation = distance(point) / 4.0;

					weights[point.column][point.row] = pow(k_e, -(deviation * deviation / 2.0));
				}
			}
			is_empty = false;
		}

		t_map_point_2d point;

		point.column = absolute_value(offset.column);
		point.row = absolute_value(offset.row);
		point <<= k_max_elevation_brush_size - brush_size;
		return weights[point.column][point.row];
	}

	VA(0x005e51e0, 0x80)
	double get_distance(t_map_point_2d const& offset)
	{
		int const     k_table_size = 66;
		static double table[k_table_size][k_table_size];
		static bool   is_empty = true;

		if (is_empty)
		{
			t_map_point_2d point;

			for (point.column = 0; point.column < k_table_size; ++point.column)
			{
				for (point.row = 0; point.row < k_table_size; ++point.row)
					table[point.column][point.row] = distance(point);
			}
			is_empty = false;
		}
		t_map_point_2d point;

		point.column = absolute_value(offset.column);
		point.row = absolute_value(offset.row);
		return table[point.column][point.row];
	}

	// One of the two tiles beside an edge is blocked. The ground has to stay flat there.
	//
	// The edge starts at the corner @ and goes in an even direction. k_offsets has the tiles on
	// both sides of it, as what to add to the row and the column of the corner:
	//
	//     +---------------------------+
	//     |  6  \               /  0  |
	//     |       \   -1,-1   /       |
	//     |         \       /         |
	//     |   0,-1      @      -1,0   |
	//     |         /       \         |
	//     |       /    0,0    \       |
	//     |  4  /               \  2  |
	//     +---------------------------+
	//
	// An odd direction goes across a tile and not along an edge.
	VA(0x005e5260, 0x18c)
	bool is_blocked_beside(t_editor_adventure_map const& adventure_map, t_level_map_point_2d const& point, int direction)
	{
		if (direction & 1)
			return false;

		typedef std::pair<t_map_point_2d, t_map_point_2d> t_tile_pair;

		static t_tile_pair const k_offsets[] = {
			t_tile_pair(t_map_point_2d(-1, -1), t_map_point_2d(-1, 0)),
			t_tile_pair(t_map_point_2d(-1, 0), t_map_point_2d(0, 0)),
			t_tile_pair(t_map_point_2d(0, 0), t_map_point_2d(0, -1)),
			t_tile_pair(t_map_point_2d(0, -1), t_map_point_2d(-1, -1)),
		};
		t_level_map_point_2d tile;

		direction >>= 1;
		tile = point + k_offsets[direction].first;
		if (adventure_map.is_valid(t_map_point_2d(tile)) && adventure_map.get_const_tile(tile).is_blocked())
			return true;
		tile = point + k_offsets[direction].second;
		if (!adventure_map.is_valid(t_map_point_2d(tile)))
			return false;
		return adventure_map.get_const_tile(tile).is_blocked();
	}

	// The corners of all tiles that have to be flat below the object.
	VA(0x005e5400, 0x2ee)
	t_point_set get_footprint_vertices(t_editor_adventure_map const& adventure_map, t_editor_adv_object const& object,
	                                   t_map_point_2d const& pos)
	{
		t_footprint const& footprint = object.get_footprint();
		t_map_point_2d     size = footprint.get_size();
		t_point_set        result;
		t_map_point_2d     offset;

		for (offset.column = 0; offset.column < size.column; offset.column++)
		{
			for (offset.row = 0; offset.row < size.row; offset.row++)
			{
				if (!footprint.is_cell_flat(offset))
					continue;

				t_map_point_2d point = pos + offset;

				if (!adventure_map.is_valid(point))
					continue;
				result.insert(point);
				result.insert(point + t_map_point_2d(0, 1));
				result.insert(point + t_map_point_2d(1, 0));
				result.insert(point + t_map_point_2d(1, 1));
			}
		}
		return result;
	}

	VA(0x005e56f0, 0x16c)
	t_point_set get_points(t_editor_adventure_map const& adventure_map, t_map_point_2d const& start, t_map_point_2d const& size)
	{
		t_point_set    result;
		t_map_point_2d end = start + size;
		t_map_point_2d point;

		for (point.column = start.column; point.column < end.column; point.column++)
		{
			for (point.row = start.row; point.row < end.row; point.row++)
			{
				if (adventure_map.is_valid(point))
					result.insert(point);
			}
		}
		return result;
	}

	// FLAGGED FOR CLEANUP (accepted for 100%): the references to the two coordinates, for the
	// registers alone. In get_flat_points the first height stands in EDI and the row
	// in EBP, and without them the two exchange. See docs/cleanup/levers.editor.md.
	inline bool is_flat(t_editor_adventure_map const& adventure_map, t_map_point_2d const& pos, int level)
	{
		int const&           row = pos.row;
		int const&           column = pos.column;
		t_level_map_point_2d point(row, column, level);
		int                  height = adventure_map.get_tile_vertex(point).get_height();

		point.row++;
		if (adventure_map.get_tile_vertex(point).get_height() != height)
			return false;
		point.column++;
		if (adventure_map.get_tile_vertex(point).get_height() != height)
			return false;
		point.row--;
		return adventure_map.get_tile_vertex(point).get_height() == height;
	}

	VA(0x005e5860, 0x26d)
	t_point_set get_flat_points(t_editor_adventure_map const& adventure_map, int level, t_map_point_2d const& start,
	                            t_map_point_2d const& size)
	{
		t_point_set    result;
		t_map_point_2d end = start + size;
		t_map_point_2d point;

		for (point.column = start.column; point.column < end.column; point.column++)
		{
			for (point.row = start.row; point.row < end.row; point.row++)
			{
				if (adventure_map.is_valid(point) && is_flat(adventure_map, point, level))
					result.insert(point);
			}
		}
		return result;
	}

	// A tile has 16 by 16 parts for the position of the mouse.
	int const k_subtile_shift = 4;
	int const k_subtile_count = 1 << k_subtile_shift;

	int const k_max_vertex_height = UCHAR_MAX; // of a corner of the tiles, which has one byte in the map

	inline int get_max_rise(t_editor_adventure_map const& adventure_map, t_level_map_point_2d const& point, int direction)
	{
		if (is_blocked_beside(adventure_map, point, direction))
			return 0;
		if (direction & 1)
			return k_max_opposite_rise;
		return k_max_side_rise;
	}

	// A heap whose values know where they stand in it, so that a value can move up when it changes.
	// t_functor tells which value comes first and keeps the index of each. update is for a value
	// that comes earlier than before.
	template <class t_type, class t_functor>
	class t_indexed_heap
	{
	public:
		t_indexed_heap(t_functor& functor);

		bool empty() const;

		t_type const& top() const;

		void pop();
		void push(t_type const& value);
		void update(t_type const& value);

	private:
		void sift_down(unsigned index);
		void sift_up(unsigned index);

		t_functor&          m_functor;
		std::vector<t_type> m_values;
	}; // SIZE(t_indexed_heap, 0x14)

	template <class t_type, class t_functor>
	t_indexed_heap<t_type, t_functor>::t_indexed_heap(t_functor& functor)
		: m_functor(functor)
	{
	}

	template <class t_type, class t_functor>
	bool t_indexed_heap<t_type, t_functor>::empty() const
	{
		return m_values.empty();
	}

	template <class t_type, class t_functor>
	t_type const& t_indexed_heap<t_type, t_functor>::top() const
	{
		return m_values.front();
	}

	template <class t_type, class t_functor>
	void t_indexed_heap<t_type, t_functor>::update(t_type const& value)
	{
		sift_up(m_functor.get_index(value));
	}

	template <class t_type, class t_functor>
	void t_indexed_heap<t_type, t_functor>::pop()
	{
		m_functor.set_index(m_values.front(), -1);
		m_values.front() = m_values.back();
		m_values.pop_back();
		if (m_values.size() > 0)
		{
			m_functor.set_index(m_values.front(), 0);
			sift_down(0);
		}
	}

	template <class t_type, class t_functor>
	void t_indexed_heap<t_type, t_functor>::push(t_type const& value)
	{
		unsigned index = m_values.size();

		m_values.push_back(value);
		m_functor.set_index(value, index);
		sift_up(index);
	}

	// Evidence: each branch moves the smaller corner up by itself, in all four instances.
	template <class t_type, class t_functor>
	void t_indexed_heap<t_type, t_functor>::sift_down(unsigned index)
	{
		t_type value = m_values[index];

		while (true)
		{
			unsigned child = index * 2 + 1;

			if (child >= m_values.size())
				break;

			unsigned right = child + 1;

			if (right < m_values.size())
			{
				if (m_functor(value, m_values[child]) && m_functor(value, m_values[right]))
					break;

				unsigned next = m_functor(m_values[right], m_values[child]) ? right : child;

				m_values[index] = m_values[next];
				m_functor.set_index(m_values[index], index);
				index = next;
			}
			else
			{
				if (m_functor(value, m_values[child]))
					break;
				m_values[index] = m_values[child];
				m_functor.set_index(m_values[index], index);
				index = child;
			}
		}
		m_values[index] = value;
		m_functor.set_index(value, index);
	}

	template <class t_type, class t_functor>
	void t_indexed_heap<t_type, t_functor>::sift_up(unsigned index)
	{
		t_type value = m_values[index];

		while (index > 0)
		{
			unsigned parent = (index + 1) / 2 - 1;

			if (!m_functor(value, m_values[parent]))
				break;
			m_values[index] = m_values[parent];
			m_functor.set_index(m_values[index], index);
			index = parent;
		}
		m_values[index] = value;
		m_functor.set_index(value, index);
	}

	class t_cell_functor
	{
	public:
		t_cell_functor(t_cell_map& cells)
			: m_cells(cells)
		{
		}

		int get_index(t_map_point_2d const& point) const
		{
			return m_cells.get(t_level_map_point_2d(point, 0)).heap_index;
		}
		void set_index(t_map_point_2d const& point, int index)
		{
			m_cells.get(t_level_map_point_2d(point, 0)).heap_index = index;
		}

	protected:
		t_cell_map& m_cells;
	};

	// The corner whose height is the nearest to the wanted one comes first.
	//
	// Evidence: the difference is a variable before its sign is tested, here and in
	// find_best_height (0x005e8ac0).
	class t_nearest_height_functor : public t_cell_functor
	{
	public:
		t_nearest_height_functor(t_cell_map& cells, int height)
			: t_cell_functor(cells), m_height(height)
		{
		}

		bool operator()(t_map_point_2d const& left, t_map_point_2d const& right) const
		{
			int left_height = m_cells.get(t_level_map_point_2d(left, 0)).new_height;
			int right_height = m_cells.get(t_level_map_point_2d(right, 0)).new_height;

			int left_distance = left_height - m_height;
			left_distance = absolute_value(left_distance);

			int right_distance = right_height - m_height;
			right_distance = absolute_value(right_distance);

			return left_distance < right_distance;
		}

	private:
		int m_height;
	}; // SIZE(t_nearest_height_functor, 0x8)

	// The highest corner comes first when the ground rises, the lowest one when it sinks.
	class t_elevation_functor : public t_cell_functor
	{
	public:
		t_elevation_functor(t_cell_map& cells, bool rises)
			: t_cell_functor(cells), m_rises(rises)
		{
		}

		bool operator()(t_map_point_2d const& left, t_map_point_2d const& right) const
		{
			int left_height = m_cells.get(t_level_map_point_2d(left, 0)).new_height;
			int right_height = m_cells.get(t_level_map_point_2d(right, 0)).new_height;

			if (m_rises)
				return left_height > right_height;
			return left_height < right_height;
		}

	private:
		bool m_rises;
	}; // SIZE(t_elevation_functor, 0x8)

	// How far a corner may go in one direction, so that the ground outside of the reach of the tool
	// can stay as it is.
	struct t_limit
	{
		t_limit(int new_height);

		int  heap_index; // k_not_in_heap if it is in none
		int  height;
		bool is_open; // the height is not final
	}; // SIZE(t_limit, 0xc)

	struct t_limits
	{
		t_limits()
			: minimum(0), maximum(k_max_vertex_height)
		{
		}

		t_limit minimum;
		t_limit maximum;
	}; // SIZE(t_limits, 0x18)

	// Those of all corners in a square.
	class t_limit_map
	{
	public:
		t_limit_map(t_map_point_2d start, int width)
			: m_start(start)
			, m_width(width)
			, m_limits(width * width)
		{
		}

		t_limits& get(t_map_point_2d const& point)
		{
			return m_limits[get_index(point)];
		}

		t_limit& get_maximum(t_map_point_2d const& point)
		{
			return get(point).maximum;
		}

		t_limit& get_minimum(t_map_point_2d const& point)
		{
			return get(point).minimum;
		}

	private:
		int get_index(t_map_point_2d const& point) const;

		t_map_point_2d        m_start;
		int                   m_width;
		std::vector<t_limits> m_limits;
	}; // SIZE(t_limit_map, 0x1c)

	class t_maximum_functor
	{
	public:
		t_maximum_functor(t_limit_map& limits)
			: m_limits(limits)
		{
		}

		int get_index(t_map_point_2d const& point) const
		{
			return m_limits.get_maximum(point).heap_index;
		}
		void set_index(t_map_point_2d const& point, int index)
		{
			m_limits.get_maximum(point).heap_index = index;
		}
		bool operator()(t_map_point_2d const& left, t_map_point_2d const& right) const
		{
			return m_limits.get_maximum(left).height < m_limits.get_maximum(right).height;
		}

	private:
		t_limit_map& m_limits;
	}; // SIZE(t_maximum_functor, 0x4)

	class t_minimum_functor
	{
	public:
		t_minimum_functor(t_limit_map& limits)
			: m_limits(limits)
		{
		}

		int get_index(t_map_point_2d const& point) const
		{
			return m_limits.get_minimum(point).heap_index;
		}
		void set_index(t_map_point_2d const& point, int index)
		{
			m_limits.get_minimum(point).heap_index = index;
		}
		bool operator()(t_map_point_2d const& left, t_map_point_2d const& right) const
		{
			return m_limits.get_minimum(left).height > m_limits.get_minimum(right).height;
		}

	private:
		t_limit_map& m_limits;
	}; // SIZE(t_minimum_functor, 0x4)

	inline t_map_point_2d get_brush_size(int size)
	{
		static t_map_point_2d const k_sizes[] = {t_map_point_2d(1, 1), t_map_point_2d(2, 2), t_map_point_2d(4, 4),
		                                         t_map_point_2d(8, 8)};

		return k_sizes[size];
	}
}

VA(0x005e5ad0, 0x40)
map_window_details::t_initializer::t_initializer()
{
	get_static_state_viewers();
}

VA(0x005e5b10, 0xb5)
void map_window_details::t_internal_map_data::update_obstacle_brush_layer_map()
{
	t_counted_ptr<t_obstacle_brush_layer_map> layer_map;

	if (s_obstacle_brush != NULL)
		layer_map = s_obstacle_brush->create_layer_map(m_adventure_map, true);
	if (layer_map.get() != NULL)
		t_map_renderer::set_obstacle_brush_layer_map(m_adventure_map, *layer_map);
	else
		t_map_renderer::clear_obstacle_brush_layer_map(m_adventure_map);
}

VA(0x005e5bd0, 0x523)
t_map_window::t_impl::t_impl(t_map_window& window, t_campaign_doc_body& doc_body, int map_id, t_map_window_client& client,
                             int minimized_count)
	: t_idle_processor(1, k_minimum_idle_delay),
	  m_window(window),
	  m_doc_body(doc_body),
	  m_map_id(map_id),
	  m_adventure_map(doc_body.get_campaign().get_map(map_id)),
	  m_client(client),
	  m_minimized_count(minimized_count),
	  m_is_mouse_inside(false),
	  m_is_brush_shown(false),
	  m_is_dragging(false),
	  m_selected_object_id(k_no_object),
	  m_stamp(0),
	  m_change_stamp(0),
	  m_tool_tip(new CToolTipCtrl),
	  m_tool_tip_object_id(k_no_object),
	  m_is_mouse_on_map(false)
{
	CWaitCursor wait_cursor;

	m_renderer.reset(new t_map_renderer(*this, m_adventure_map));
	if (!s_enable_animation)
		m_renderer->enable_animation(false);
	m_cells.initialize(m_adventure_map.get_size(), 1, k_adventure_tile_height, t_cell());

	t_window_set& windows = get_windows();

	windows.insert(&m_window);
	try
	{
		t_internal_map_list&          list = get_internal_map_list();
		t_internal_map_list::iterator i = list.find(t_map_key(m_doc_body, m_map_id));

		if (i != list.end())
		{
			m_map_data = i;
			m_map_data->second->add_window(&m_window);
		}
		else
		{
			t_shared_ptr<map_window_details::t_internal_map_data> data(
				new map_window_details::t_internal_map_data(m_doc_body, m_map_id));

			m_map_data = list.insert(std::make_pair(t_map_key(m_doc_body, m_map_id), data)).first;
			try
			{
				m_map_data->second->add_window(&m_window);
			}
			catch (...)
			{
				list.erase(m_map_data);
				throw;
			}
		}
	}
	catch (...)
	{
		windows.erase(&m_window);
		throw;
	}
}

VA(0x005e63a0, 0x218)
t_map_window::t_impl::~t_impl()
{
	int count = m_map_data->second->remove_window(&m_window);

	if (count <= 0)
	{
		t_internal_map_list& list = get_internal_map_list();

		list.erase(m_map_data);
	}
	get_windows().erase(&m_window);
}

// The only tool of a window's tool tip, which tells the object under the mouse. This name is ours.
UINT const k_tool_tip_id = 1;

VA(0x005e65c0, 0x29)
void t_map_window::t_impl::clear_tool_tip()
{
	if (m_tool_tip_object_id != k_no_object)
	{
		m_tool_tip->DelTool(&m_window, k_tool_tip_id);
		m_tool_tip_object_id = k_no_object;
	}
}

// The brush stays where it is until the mouse is well inside another tile.
//
// Along each axis, in sixteenths of a tile from the first tile of the brush. In a brush of several
// tiles the mouse holds the middle of the square:
//
//             -8          0                 16         24
//   ----------+-----------+=================+-----------+----------
//     moves       stays      the brush's tile   stays      moves
VA(0x005e65f0, 0x13b)
t_map_point_2d t_map_window::t_impl::get_brush_pos(t_screen_point const& point) const
{
	t_map_point_2d subtile;

	m_renderer->subtile_hit_test(m_renderer->clamp_to_map(point), subtile);
	subtile = subtile - (get_brush_size(s_brush_size) * k_subtile_count - t_map_point_2d(k_subtile_count, k_subtile_count)) / 2;
	if (m_is_brush_shown)
	{
		t_map_point_2d brush_pos = m_brush_pos << k_subtile_shift;

		if (subtile.row >= brush_pos.row - k_subtile_count / 2 && subtile.row < brush_pos.row + k_subtile_count * 3 / 2
		    && subtile.column >= brush_pos.column - k_subtile_count / 2
		    && subtile.column < brush_pos.column + k_subtile_count * 3 / 2)
			return m_brush_pos;
	}
	return subtile >> k_subtile_shift;
}

VA(0x005e6730, 0x122)
t_map_point_2d t_map_window::t_impl::get_drag_pos(t_screen_point const& point) const
{
	t_screen_point pos = point - m_drag_data->offset;
	t_map_point_2d size = m_drag_data->object->get_footprint().get_size();

	pos.x += (size.column - size.row) * k_adventure_tile_width / 4;
	pos.y += (size.row + size.column) * k_adventure_tile_height / 4;
	pos = m_renderer->clamp_to_map(pos);

	t_map_point_2d subtile;

	m_renderer->subtile_hit_test(pos, subtile);
	subtile -= size * k_subtile_count / 2;
	return (subtile + t_map_point_2d(k_subtile_count, k_subtile_count) / 2) >> k_subtile_shift;
}

VA(0x005e6860, 0xa0)
t_screen_point t_map_window::t_impl::get_drag_screen_pos(t_map_point_2d const& pos) const
{
	t_screen_point result = m_adventure_map.get_screen_point(pos);

	result -= m_renderer->get_view_pos();

	result.y -= m_adventure_map.compute_height(*m_drag_data->object, t_level_map_point_2d(pos, m_renderer->get_view_level()));
	return result;
}

VA(0x005e6900, 0x16a)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_map_window::t_impl::create_back_buffer(t_screen_point const& size)
{
	m_back_buffer = new t_mfc_dib_section<unsigned short>(size.x, size.y);
	return m_back_buffer;
}

inline t_cell& t_map_window::t_impl::get_cell(t_editor_adventure_map const& adventure_map, t_level_map_point_2d const& point)
{
	t_cell& cell = m_cells.get(t_level_map_point_2d(point, 0));

	if (cell.stamp != m_stamp)
	{
		cell.stamp = m_stamp;
		cell.original_height = adventure_map.get_tile_vertex(point).get_height();
		cell.height = cell.original_height;
		cell.new_height = cell.original_height;
		cell.heap_index = k_not_in_heap;
		cell.is_open = true;
	}
	return cell;
}

// How much ground has to be moved until the object stands level at the height. What goes up counts
// against what goes down. A corner that moves counts 8 beside the levels that it moves.
VA(0x005e6a70, 0x534)
int t_map_window::t_impl::compute_height_change(t_editor_adventure_map const& adventure_map, t_editor_adv_object const& object,
                                                t_level_map_point_2d const& pos, int height)
{
	t_nearest_height_functor                                 functor(m_cells, height);
	t_indexed_heap<t_map_point_2d, t_nearest_height_functor> heap(functor);

	{
		t_point_set           points;
		t_point_set::iterator point;

		get_footprint_vertices(adventure_map, object, pos).swap(points);
		for (point = points.begin(); point != points.end(); ++point)
		{
			t_map_point_2d       vertex(*point);
			t_level_map_point_2d start(vertex, pos.level);
			t_cell&              cell = get_cell(adventure_map, start);

			cell.new_height = height;
			heap.push(vertex);
		}
	}

	int result = 0;

	while (!heap.empty())
	{
		t_map_point_2d point = heap.top();

		heap.pop();

		t_level_map_point_2d location(point, pos.level);
		t_cell&              cell = get_cell(adventure_map, location);

		if (cell.new_height > cell.height)
			result += 8;
		else if (cell.new_height < cell.height)
			result -= 8;

		result += cell.new_height - cell.height;
		cell.height = cell.new_height;
		cell.is_open = false;

		for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_map_point_2d const& offset = get_direction_offset(direction);
			t_map_point_2d        neighbor(point + offset);

			if (!adventure_map.is_vertex_valid(neighbor))
				continue;

			t_level_map_point_2d next(neighbor, pos.level);
			t_cell&              neighbor_cell = get_cell(adventure_map, next);

			if (!neighbor_cell.is_open)
				continue;

			int max_rise = get_max_rise(adventure_map, t_level_map_point_2d(point, pos.level), direction);

			if (neighbor_cell.new_height < cell.height - max_rise || neighbor_cell.new_height > cell.height + max_rise)
			{
				if (neighbor_cell.new_height < cell.height)
					neighbor_cell.new_height = cell.height - max_rise;
				else
					neighbor_cell.new_height = cell.height + max_rise;

				if (neighbor_cell.heap_index == k_not_in_heap)
					heap.push(neighbor);
				else
					heap.update(neighbor);
			}
		}
	}
	m_stamp++;
	return result;
}

VA(0x005e6fe0, 0x46)
bool t_map_window::t_impl::can_paste() const
{
	std::auto_ptr<t_editor_adv_object> object(
		paste_from_clipboard(m_window, k_adv_object_source_paste_test, s_adv_object_clipboard_format));

	return object.get() != NULL;
}

// Pastes at the mouse or, if that is not on the map, beside the selected object or in the middle of
// the window.
VA(0x005e7030, 0x3f5)
void t_map_window::t_impl::paste(bool at_mouse, CPoint point)
{
	std::auto_ptr<t_editor_adv_object> object
		= paste_from_clipboard(m_window, k_adv_object_source_paste_test, s_adv_object_clipboard_format);

	if (object.get() == NULL)
		return;

	t_level_map_point_2d pos;
	bool                 is_visible = at_mouse;

	if (is_visible)
	{
		CRect rect;

		m_window.GetWindowRect(&rect);
		if (point.x >= rect.left && point.x < rect.right && point.y >= rect.top && point.y < rect.bottom)
		{
			CPoint client_point = point;

			m_window.ScreenToClient(&client_point);

			t_screen_point screen_point(client_point.x, client_point.y);

			screen_point = m_renderer->clamp_to_map(screen_point);
			if (m_renderer->tile_hit_test(screen_point, pos))
				pos.level = m_renderer->get_view_level();
			else
				is_visible = false;
		}
		else
			is_visible = false;
	}
	if (!is_visible)
	{
		if (m_selected_object_id != k_no_object)
		{
			pos = m_adventure_map.get_object_pos(m_selected_object_id);
			for (int distance = 2; distance > 0; distance--)
			{
				if (m_adventure_map.is_valid(pos + t_map_point_2d(0, distance)))
				{
					pos.column += distance;
					break;
				}
			}
		}
		else
		{
			CRect rect;

			m_window.GetClientRect(&rect);
			pos.level = m_renderer->get_view_level();
			t_screen_point screen_point((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);

			screen_point = m_renderer->clamp_to_map(screen_point);
			if (!m_renderer->tile_hit_test(screen_point, pos))
			{
				pos.row = 0;
				pos.column = m_adventure_map.get_row_start(0);
			}
		}
	}
	set_mode(k_map_window_select);
	m_renderer->set_view_level(pos.level);

	int object_id = place_object(object, pos);

	select_object(object_id);
	m_window.SetFocus();
	if (!is_visible)
		center_on_object(object_id);
}

namespace
{
	typedef std::bitset<k_map_window_mode_count> t_mode_set;

	// The tools that show a square of tiles at the mouse.
	VA(0x005e7430, 0x4d)
	inline t_mode_set const& get_brush_modes()
	{
		static t_mode_set modes;
		static bool       is_initialized = false;

		if (!is_initialized)
		{
			modes.set(k_map_window_erase);
			modes.set(k_map_window_terrain);
			modes.set(k_map_window_road);
			modes.set(k_map_window_rock_terrain);
			modes.set(k_map_window_obstacles);
			is_initialized = true;
		}
		return modes;
	}
}

// Moves the view by the step that is due.
inline void t_map_window::t_impl::scroll()
{
	if (m_scroll_step != t_screen_point(0, 0))
	{
		m_client.on_view_moved(m_window, m_renderer->get_view_pos() + m_scroll_step);
		m_scroll_step = t_screen_point(0, 0);
	}
}

inline void t_map_window::t_impl::scroll_to(t_screen_point const& pos)
{
	m_scroll_step = pos - m_renderer->get_view_pos();
	scroll();
}

VA(0x005e7480, 0x1cc)
void t_map_window::t_impl::center_on_object(int const& object_id)
{
	t_screen_point pos = m_adventure_map.get_screen_point(m_adventure_map.get_object_pos(object_id));
	t_screen_rect  view_rect = m_window.get_view_rect();

	pos -= t_screen_point(view_rect.width() / 2, view_rect.height() / 2);
	if (pos.x < 0)
		pos.x = 0;
	if (pos.x > m_adventure_map.get_view_size().x - view_rect.width())
		pos.x = m_adventure_map.get_view_size().x - view_rect.width();
	if (pos.y < -k_max_tile_height)
		pos.y = -k_max_tile_height;
	if (pos.y > m_adventure_map.get_view_size().y - view_rect.height())
		pos.y = m_adventure_map.get_view_size().y - view_rect.height();
	scroll_to(pos);

	int level = m_adventure_map.get_object_pos(object_id).level;

	m_renderer->set_view_level(level);
	m_client.on_view_level_changed(m_window, level);
}

VA(0x005e7650, 0x5a1)
t_height_map t_map_window::t_impl::get_height_changes(t_editor_adventure_map const& adventure_map,
                                                      t_editor_adv_object const& object, t_level_map_point_2d const& pos,
                                                      int height)
{
	t_nearest_height_functor                                 functor(m_cells, height);
	t_indexed_heap<t_map_point_2d, t_nearest_height_functor> heap(functor);

	{
		t_point_set           points;
		t_point_set::iterator point;

		get_footprint_vertices(adventure_map, object, pos).swap(points);
		for (point = points.begin(); point != points.end(); ++point)
		{
			t_map_point_2d vertex = *point;
			t_cell&        cell = get_cell(adventure_map, t_level_map_point_2d(vertex, pos.level));

			cell.new_height = height;
			heap.push(vertex);
		}
	}

	t_height_map result;

	while (!heap.empty())
	{
		t_map_point_2d point = heap.top();

		heap.pop();

		t_cell& cell = get_cell(adventure_map, t_level_map_point_2d(point, pos.level));

		if (cell.new_height != cell.height)
		{
			result.insert(t_height_map::value_type(point, cell.new_height));
			cell.height = cell.new_height;
		}
		cell.is_open = false;

		for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_map_point_2d const& offset = get_direction_offset(direction);
			t_map_point_2d        neighbor(point + offset);

			if (!adventure_map.is_vertex_valid(neighbor))
				continue;

			t_cell& neighbor_cell = get_cell(adventure_map, t_level_map_point_2d(neighbor, pos.level));

			if (!neighbor_cell.is_open)
				continue;

			int max_rise = get_max_rise(adventure_map, t_level_map_point_2d(point, pos.level), direction);

			if (neighbor_cell.new_height < cell.height - max_rise || neighbor_cell.new_height > cell.height + max_rise)
			{
				if (neighbor_cell.new_height < cell.height)
					neighbor_cell.new_height = cell.height - max_rise;
				else
					neighbor_cell.new_height = cell.height + max_rise;

				if (neighbor_cell.heap_index == k_not_in_heap)
					heap.push(neighbor);
				else
					heap.update(neighbor);
			}
		}
	}
	m_stamp++;
	return result;
}

// Uses the tool on the tiles below the brush.
VA(0x005e7cf0, 0x368)
void t_map_window::t_impl::paint()
{
	int            level = m_renderer->get_view_level();
	t_map_point_2d size = get_brush_size(s_brush_size);

	switch (s_mode)
	{
	case k_map_window_erase:
		m_doc_body.erase_objects(m_map_id, level, get_points(m_adventure_map, m_brush_pos, size));
		break;
	case k_map_window_terrain:
	{
		t_point_set points;

		// Water and swamp are flat.
		bool flat = s_terrain_type == k_terrain_water || s_terrain_type == k_terrain_swamp;

		if (flat)
			get_flat_points(m_adventure_map, level, m_brush_pos, size).swap(points);
		else
			get_points(m_adventure_map, m_brush_pos, size).swap(points);
		m_doc_body.paint_terrain(m_map_id, s_terrain_type, s_terrain_subtype, level, points);
		break;
	}
	case k_map_window_road:
		m_doc_body.paint_road(m_map_id, s_road_type, level, get_points(m_adventure_map, m_brush_pos, size));
		break;
	case k_map_window_rock_terrain:
		m_doc_body.paint_rock_terrain(m_map_id, s_rock_terrain_type, level,
		                              get_flat_points(m_adventure_map, level, m_brush_pos, size));
		break;
	case k_map_window_obstacles:
		m_doc_body.paint_obstacle_area(m_map_id, s_obstacle_brush, s_obstacle_brush_erases, level,
		                               get_points(m_adventure_map, m_brush_pos, size));
		break;
	}
	m_window.UpdateWindow();
}

namespace
{
	inline t_quad<int> get_vertex_heights(t_editor_adventure_map const& adventure_map, t_level_map_point_2d const& tile)
	{
		t_quad<t_abstract_adventure_tile_vertex const&> vertices = adventure_map.get_tile_vertex_quad(tile);

		return t_quad<int>(vertices.left.get_height(), vertices.top.get_height(), vertices.right.get_height(),
		                   vertices.bottom.get_height());
	}

	// From the first tile of a brush to another one, in pixels. The next row lies 32 to the left
	// and 16 down, the next column 32 to the right and 16 down. A brush of 2 by 2 tiles, with the
	// row and the column of each:
	//
	//     +-----------------------+
	//     |          / \          |
	//     |        / 0,0 \        |
	//     |      / \     / \      |
	//     |    / 1,0 \ / 0,1 \    |
	//     |    \     / \     /    |
	//     |      \ / 1,1 \ /      |
	//     |        \     /        |
	//     |          \ /          |
	//     +-----------------------+
	inline t_screen_point get_tile_offset(t_map_point_2d const& offset)
	{
		return t_screen_point((offset.column - offset.row) * k_adventure_tile_width / 2,
		                      (offset.row + offset.column) * k_adventure_tile_height / 2);
	}

	inline int get_max_elevation_distance_value()
	{
		// The last one is for the choice without a limit.
		static int const k_distances[] = {8, 16, 32, 64, 64};

		return k_distances[s_max_elevation_distance];
	}
}

// Raises or lowers the ground below the brush by as much as the mouse has moved since the button
// went down. What lies around it follows where it would become too steep.
VA(0x005e8060, 0x5c5)
void t_map_window::t_impl::drag_elevation(int y)
{
	int height_change = m_elevation_start_y - y;

	if (height_change == m_height_change)
		return;
	m_height_change = height_change;

	int                                                 level = m_renderer->get_view_level();
	int                                                 max_distance = get_max_elevation_distance_value();
	t_elevation_functor                                 functor(m_cells, m_height_change >= 0);
	t_indexed_heap<t_map_point_2d, t_elevation_functor> heap(functor);
	t_map_point_2d                                      offset;
	int                                                 size = k_elevation_brush_sizes[s_elevation_brush_size];

	for (offset.column = -size; offset.column <= size; offset.column++)
	{
		for (offset.row = -size; offset.row <= size; offset.row++)
		{
			t_map_point_2d point(m_elevation_center + offset);

			if (!m_adventure_map.is_vertex_valid(point))
				continue;

			t_cell& cell = get_elevation_cell(point);
			int     minimum;
			int     maximum;

			if (s_max_elevation_distance == k_unlimited_elevation_distance)
			{
				minimum = 0;
				maximum = k_max_vertex_height;
			}
			else
			{
				if (get_distance(offset) > max_distance)
					continue;
				minimum = cell.minimum;
				maximum = cell.maximum;
			}
			cell.new_height = int(get_gauss_weight(s_elevation_brush_size, offset) * m_height_change + cell.original_height);
			if (cell.new_height < minimum)
				cell.new_height = minimum;
			else if (cell.new_height > maximum)
				cell.new_height = maximum;
			heap.push(point);
		}
	}

	t_height_map height_map;

	while (!heap.empty())
	{
		t_map_point_2d point = heap.top();

		heap.pop();

		t_cell& cell = get_elevation_cell(point);

		if (cell.new_height != cell.height)
		{
			t_height_map::value_type change(point, cell.new_height);

			height_map.insert(change);
			cell.height = cell.new_height;
		}
		cell.is_open = false;

		int height = cell.height;

		if (m_height_change < 0)
			height = -height;
		for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_map_point_2d const& direction_offset = get_direction_offset(direction);
			t_map_point_2d        neighbor(point + direction_offset);

			if (!m_adventure_map.is_vertex_valid(neighbor))
				continue;

			t_cell& neighbor_cell = get_elevation_cell(neighbor);

			if (!neighbor_cell.is_open)
				continue;

			int neighbor_height = neighbor_cell.new_height;

			if (m_height_change < 0)
				neighbor_height = -neighbor_height;

			t_level_map_point_2d location(point, level);
			int                  max_rise = get_max_rise(m_adventure_map, location, direction);

			if (height - neighbor_height <= max_rise)
			{
				if (neighbor_cell.heap_index == k_not_in_heap && neighbor_cell.height != neighbor_cell.new_height)
					heap.push(neighbor);
			}
			else
			{
				neighbor_height = height - max_rise;
				neighbor_cell.new_height = m_height_change < 0 ? -neighbor_height : neighbor_height;
				if (neighbor_cell.heap_index == k_not_in_heap)
					heap.push(neighbor);
				else
					heap.update(neighbor);
			}
		}
	}
	m_change_stamp++;
	if (!height_map.empty())
	{
		m_doc_body.apply_height_map(m_map_id, level, height_map);
		m_window.UpdateWindow();
	}
}

namespace
{
	class t_is_system_object_func
	{
	public:
		t_is_system_object_func(t_editor_adventure_map const& adventure_map)
			: m_adventure_map(adventure_map)
		{
		}

		int operator()(int object_id) const
		{
			return get_subtype<t_editor_system_adv_object>(m_adventure_map.get_editor_object(object_id)) != NULL;
		}

	private:
		t_editor_adventure_map const& m_adventure_map;
	}; // SIZE(t_is_system_object_func, 0x4)
}

inline int t_map_window::t_impl::get_object_at(t_screen_point const& point) const
{
	return m_renderer->adv_object_hit_test(point, t_is_system_object_func(m_adventure_map));
}

inline void t_map_window::t_impl::draw_brush(CDC& dc) const
{
	CRect rect;

	dc.GetClipBox(&rect);
	draw_brush(dc, t_screen_rect(rect.left, rect.top, rect.right, rect.bottom));
}

// Drawing it a second time takes it away again.
VA(0x005e8660, 0x330)
void t_map_window::t_impl::draw_brush(CDC& dc, t_screen_rect const& clip) const
{
	CPen pen;

	pen.CreateStockObject(WHITE_PEN);

	t_dc_selection<CPen> selection(dc, &pen);
	t_dc_drawing_mode    drawing_mode(dc, R2_XORPEN);
	t_screen_point       origin(m_adventure_map.get_screen_point(m_brush_pos));

	origin -= m_renderer->get_view_pos();
	origin.x -= k_adventure_tile_width / 2;

	t_map_point_2d size(get_brush_size(s_brush_size));
	t_map_point_2d offset;

	for (offset.column = 0; offset.column < size.column; offset.column++)
	{
		for (offset.row = 0; offset.row < size.row; offset.row++)
		{
			t_map_point_2d tile = m_brush_pos + offset;

			if (!m_adventure_map.is_valid(tile))
				continue;

			t_screen_point pos(origin + get_tile_offset(offset));

			if (pos.x + k_adventure_tile_width < clip.left || pos.x >= clip.right)
				continue;

			t_quad<int> heights
				= get_vertex_heights(m_adventure_map, t_level_map_point_2d(tile, m_renderer->get_view_level()));
			int left_y = pos.y - heights.left + k_adventure_tile_height / 2;
			int top = pos.y - heights.top;
			int right_y = pos.y - heights.right + k_adventure_tile_height / 2;
			int bottom = pos.y - heights.bottom + k_adventure_tile_height;

			if (left_y < top)
				top = left_y;
			else if (left_y > bottom)
				bottom = left_y;
			if (right_y < top)
				top = right_y;
			else if (right_y > bottom)
				bottom = right_y;
			if (bottom < clip.top || top >= clip.bottom)
				continue;
			draw_tile(dc, pos, clip, heights);
		}
	}
}

// A frame around the selected object. Drawing it a second time takes it away again.
VA(0x005e8990, 0x12e)
void t_map_window::t_impl::draw_selection(CDC& dc) const
{
	t_screen_rect rect = m_renderer->get_adv_object_extent(m_selected_object_id);
	CPen          pen;

	pen.CreateStockObject(WHITE_PEN);

	t_dc_selection<CPen> selection(dc, &pen);
	t_dc_drawing_mode    drawing_mode(dc, R2_XORPEN);

	dc.MoveTo(rect.left, rect.top);
	dc.LineTo(rect.right - 1, rect.top);
	dc.LineTo(rect.right - 1, rect.bottom - 1);
	dc.LineTo(rect.left, rect.bottom - 1);
	dc.LineTo(rect.left, rect.top);
}

// The height for the object where the least ground has to be moved.
VA(0x005e8ac0, 0x27b)
int t_map_window::t_impl::find_best_height(t_editor_adventure_map const& adventure_map, t_editor_adv_object const& object,
                                           t_level_map_point_2d const& pos)
{
	int height = adventure_map.compute_height(object, pos);

	if (!object.get_footprint().are_any_cells_flat())
		return height;

	int maximum = 0;
	int minimum = 0;

	{
		t_point_set points;

		get_footprint_vertices(adventure_map, object, pos).swap(points);

		t_point_set::iterator point = points.begin();

		if (!points.empty())
		{
			maximum = adventure_map.get_const_tile_vertex(t_level_map_point_2d(*point, pos.level)).get_height();
			minimum = maximum;
			for (++point; point != points.end(); ++point)
			{
				int vertex_height = adventure_map.get_const_tile_vertex(t_level_map_point_2d(*point, pos.level)).get_height();

				if (vertex_height > maximum)
					maximum = vertex_height;
				else if (vertex_height < minimum)
					minimum = vertex_height;
			}
		}
	}
	if (maximum == minimum)
		return maximum;

	int best_height;
	int best_change;
	int up = compute_height_change(adventure_map, object, pos, maximum);
	int down = -compute_height_change(adventure_map, object, pos, minimum);

	if (up < down)
	{
		best_change = up;
		best_height = maximum;
	}
	else
	{
		best_change = down;
		best_height = minimum;
	}
	while (maximum - minimum > 1)
	{
		int middle = (maximum + minimum) / 2;
		int change = compute_height_change(adventure_map, object, pos, middle);
		int size = change < 0 ? -change : change;

		if (size < best_change)
		{
			best_change = size;
			best_height = middle;
		}
		else if (size == best_change)
		{
			int distance = middle - height;
			distance = absolute_value(distance);

			int best_distance = best_height - height;
			best_distance = absolute_value(best_distance);

			if (distance < best_distance)
				best_height = middle;
		}

		if (change > 0)
			maximum = middle;
		else if (change < 0)
			minimum = middle;
		else
			break;
	}
	return best_height;
}

VA(0x005e8d40, 0xf9)
t_cell& t_map_window::t_impl::get_elevation_cell(t_map_point_2d const& point)
{
	t_cell& cell = m_cells.get(t_level_map_point_2d(point, 0));

	if (cell.stamp != m_stamp)
	{
		cell.stamp = m_stamp;
		cell.change_stamp = k_no_stamp;
		cell.original_height
			= m_adventure_map.get_tile_vertex(t_level_map_point_2d(point, m_renderer->get_view_level())).get_height();
		cell.distance = distance(point - m_elevation_center);
	}
	if (cell.change_stamp != m_change_stamp)
	{
		cell.change_stamp = m_change_stamp;
		cell.height
			= m_adventure_map.get_tile_vertex(t_level_map_point_2d(point, m_renderer->get_view_level())).get_height();
		cell.new_height = cell.original_height;
		cell.heap_index = k_not_in_heap;
		cell.is_open = true;
	}
	return cell;
}

VA(0x005e8e40, 0x345)
void t_map_window::t_impl::move_object(int object_id, t_map_point_2d const& pos)
{
	t_editor_adv_object const& object = m_adventure_map.get_editor_object(object_id);
	int                        level = m_renderer->get_view_level();
	t_footprint const&         footprint = object.get_footprint();
	t_level_map_point_2d       new_pos(pos, level);

	if (footprint.are_any_cells_flat())
	{
		t_level_map_point_2d old_pos = m_adventure_map.get_object_pos(object_id);
		t_height_map         height_map;

		if (old_pos.level != level)
			get_height_changes(m_adventure_map, object, new_pos, find_best_height(m_adventure_map, object, new_pos))
				.swap(height_map);
		else
		{
			t_editor_adventure_map adventure_map(m_adventure_map);

			// The ground below its old place does not hold it any more.
			adventure_map.float_object(object_id);
			get_height_changes(adventure_map, object, new_pos, find_best_height(m_adventure_map, object, new_pos))
				.swap(height_map);
		}
		m_doc_body.move_object(m_map_id, object_id, new_pos, level, height_map);
	}
	else
		m_doc_body.move_object(m_map_id, object_id, new_pos);
}

// When the two squares overlap, redraw only the tiles outside the other square.
//
// Evidence: the box of the clip shares its place in the frame with later objects, so it has a scope
// of its own, as in OnPaint. It is no function's: the clip rectangle is set to zero in front of the
// call and assigned behind it.
//
// FLAGGED FOR CLEANUP (accepted for 100%): the two tests for a tile outside of the other square,
// written out where a function belongs. See docs/cleanup/levers.editor.md.
VA(0x005e9190, 0x62e)
void t_map_window::t_impl::move_brush(t_map_point_2d const& pos)
{
	if (m_is_brush_shown)
	{
		CClientDC            dc(&m_window);
		t_map_point_2d const size(get_brush_size(s_brush_size));

		if (pos.row < m_brush_pos.row + size.row && m_brush_pos.row < pos.row + size.row
		    && pos.column < m_brush_pos.column + size.column && m_brush_pos.column < pos.column + size.column)
		{
			t_screen_rect clip;

			{
				CRect clip_box;

				dc.GetClipBox(&clip_box);
				clip = to_screen_rect(clip_box);
			}

			CPen pen;

			pen.CreateStockObject(WHITE_PEN);

			t_dc_selection<CPen> selection(dc, &pen);
			t_dc_drawing_mode    drawing_mode(dc, R2_XORPEN);
			t_screen_point       old_origin(m_adventure_map.get_screen_point(m_brush_pos));

			old_origin -= m_renderer->get_view_pos();
			old_origin.x -= k_adventure_tile_width / 2;

			t_screen_point new_origin(m_adventure_map.get_screen_point(pos));

			new_origin -= m_renderer->get_view_pos();
			new_origin.x -= k_adventure_tile_width / 2;

			int const      level = m_renderer->get_view_level();
			t_map_point_2d offset;

			for (offset.column = 0; offset.column < size.column; offset.column++)
			{
				for (offset.row = 0; offset.row < size.row; offset.row++)
				{
					t_map_point_2d const old_tile(m_brush_pos + offset);

					if (m_adventure_map.is_valid(old_tile))
					{
						if (old_tile.row < pos.row || old_tile.row >= pos.row + size.row
						    || old_tile.column < pos.column || old_tile.column >= pos.column + size.column)
						{
							t_screen_point tile_pos(old_origin + get_tile_offset(offset));
							t_quad<int>    heights(get_vertex_heights(m_adventure_map, t_level_map_point_2d(old_tile, level)));

							draw_tile(dc, tile_pos, clip, heights);
						}
					}

					t_map_point_2d const new_tile(pos + offset);

					if (m_adventure_map.is_valid(new_tile))
					{
						if (new_tile.row < m_brush_pos.row || new_tile.row >= m_brush_pos.row + size.row
						    || new_tile.column < m_brush_pos.column || new_tile.column >= m_brush_pos.column + size.column)
						{
							t_screen_point tile_pos(new_origin + get_tile_offset(offset));
							t_quad<int>    heights(get_vertex_heights(m_adventure_map, t_level_map_point_2d(new_tile, level)));

							draw_tile(dc, tile_pos, clip, heights);
						}
					}
				}
			}
		}
		else
		{
			draw_brush(dc);
			m_brush_pos = pos;
			draw_brush(dc);
		}
	}
	m_brush_pos = pos;
}

// The frame has been taken away before the object moved.
VA(0x005e97c0, 0x73)
void t_map_window::t_impl::on_adv_object_moved(int object_id)
{
	if (s_mode == k_map_window_select && object_id == m_selected_object_id)
	{
		CClientDC dc(&m_window);

		draw_selection(dc);
	}
}

inline t_screen_rect t_map_window::t_impl::get_drag_rect(t_map_point_2d const& pos) const
{
	t_editor_adv_object const& object = *m_drag_data->object;

	return object.get_rect() + get_drag_screen_pos(pos);
}

inline DROPEFFECT t_map_window::t_impl::get_drop_effect(DWORD key_state) const
{
	if (!m_doc_body.can_place_object(m_map_id, *m_drag_data->object,
	                                 t_level_map_point_2d(m_drag_pos, m_renderer->get_view_level())))
		return DROPEFFECT_NONE;
	if ((m_drag_data->source_map == NULL && !(key_state & MK_SHIFT)) || (key_state & MK_CONTROL))
		return DROPEFFECT_COPY;
	return DROPEFFECT_MOVE;
}

VA(0x005e9840, 0x271)
DROPEFFECT t_map_window::t_impl::on_drag_enter(COleDataObject* data_object, DWORD key_state, CPoint point)
{
	if (!data_object->IsDataAvailable(s_adv_object_clipboard_format))
		return DROPEFFECT_NONE;

	t_owned_ptr<t_drag_data> data;

	{
		t_owned_ptr<CFile> file(data_object->GetFileData(s_adv_object_clipboard_format));
		t_mfc_file_buffer  buffer(*file);

		data = read(buffer);
	}
	if (data.get() == NULL)
		return DROPEFFECT_NONE;
	m_drag_data.reset(data.release());
	m_drag_pos = get_drag_pos(t_screen_point(point.x, point.y));
	t_screen_rect rect = get_drag_rect(m_drag_pos);

	m_window.InvalidateRect(&CRect(rect));
	m_window.UpdateWindow();
	return get_drop_effect(key_state);
}

inline void t_map_window::t_impl::on_drag_leave()
{
	if (m_drag_data.get() != NULL)
	{
		t_screen_rect rect = get_drag_rect(m_drag_pos);

		m_drag_data.reset();
		m_window.InvalidateRect(&CRect(rect), FALSE);
		m_window.UpdateWindow();
	}
}

// Evidence: as in the object list, one CRect serves for both invalidations. The two calls to
// CopyRect at 0x5e9bf6 and 0x5e9c38 write the place previously used for the screen positions, so it
// has a scope of its own. With two temporaries the second one takes the place of new_rect.
VA(0x005e9ac0, 0x205)
DROPEFFECT t_map_window::t_impl::on_drag_over(COleDataObject* data_object, DWORD key_state, CPoint point)
{
	if (m_drag_data.get() == NULL)
		return DROPEFFECT_NONE;

	t_map_point_2d pos = get_drag_pos(t_screen_point(point.x, point.y));

	if (pos != m_drag_pos)
	{
		t_screen_rect old_rect = get_drag_rect(m_drag_pos);
		t_screen_rect new_rect = get_drag_rect(pos);

		m_drag_pos = pos;

		{
			CRect rect(old_rect);

			m_window.InvalidateRect(&rect, FALSE);
			rect = new_rect;
			m_window.InvalidateRect(&rect, FALSE);
		}

		m_window.UpdateWindow();
	}
	return get_drop_effect(key_state);
}

// An object that is moved inside its map stays there until the window it was dragged from hears
// where it was dropped.
VA(0x005e9cd0, 0x2c1)
bool t_map_window::t_impl::on_drop(COleDataObject* data_object, DROPEFFECT effect, CPoint point)
{
	if (m_drag_data.get() == NULL)
		return false;

	t_screen_rect            rect = get_drag_rect(m_drag_pos);
	t_map_point_2d           pos = get_drag_pos(t_screen_point(point.x, point.y));
	t_owned_ptr<t_drag_data> data(m_drag_data.release());

	m_window.InvalidateRect(&CRect(rect), FALSE);
	if (!(effect & DROPEFFECT_MOVE) || data->source_map != &m_adventure_map)
	{
		set_mode(k_map_window_select);

		std::auto_ptr<t_editor_adv_object> object(data->object.release());

		select_object(place_object(object, pos));
		m_window.SetFocus();
	}
	else
	{
		std::auto_ptr<t_level_map_point_2d> drop_pos(new t_level_map_point_2d);

		*drop_pos = t_level_map_point_2d(pos, m_renderer->get_view_level());
		m_map_data->second->set_drop_pos(drop_pos);
	}
	return true;
}

VA(0x005e9fa0, 0x51)
void map_window_details::t_internal_map_data::set_drop_pos(std::auto_ptr<t_level_map_point_2d> pos)
{
	m_drop_pos = pos;
}

void t_map_window::t_impl::on_mouse_left()
{
	m_is_mouse_inside = false;
	suspend_idle_processing();

	static t_mode_set const& s_brush_modes = get_brush_modes();

	if (s_brush_modes[s_mode])
		hide_brush();
	if (s_mode == k_map_window_select)
		clear_tool_tip();
	if (m_is_mouse_on_map)
		m_client.on_mouse_left(m_window);
}

// Windows does not tell when the mouse leaves the window.
VA(0x005ea000, 0x264)
void t_map_window::t_impl::on_idle()
{
	scroll();
	if (m_is_mouse_inside && CWnd::GetCapture() != &m_window)
	{
		CPoint point;

		GetCursorPos(&point);
		if (CWnd::WindowFromPoint(point) != &m_window)
			on_mouse_left();
		else
		{
			CRect rect;

			m_window.GetClientRect(&rect);
			m_window.ClientToScreen(&rect);
			if (!rect.PtInRect(point))
				on_mouse_left();
		}
	}
	if (m_is_mouse_inside && s_mode == k_map_window_select)
	{
		CPoint point;
		CRect  rect;

		GetCursorPos(&point);
		m_window.ScreenToClient(&point);
		m_window.GetClientRect(&rect);
		if (rect.PtInRect(point))
			set_tool_tip_object(get_object_at(t_screen_point(point.x, point.y)));
	}
}

VA(0x005ea270, 0x17a)
void t_map_window::t_impl::on_mode_changed(t_map_window_mode old_mode, t_map_window_mode new_mode)
{
	switch (old_mode)
	{
	case k_map_window_obstacles:
		m_doc_body.erase_obstacle_areas();
		break;
	case k_map_window_select:
		clear_tool_tip();
		select_object(k_no_object);
		break;
	}

	static t_mode_set const& s_brush_modes = get_brush_modes();

	if (s_brush_modes[old_mode])
	{
		if (!s_brush_modes[new_mode] && m_is_brush_shown)
			hide_brush();
	}
	else if (s_brush_modes[new_mode] && m_is_mouse_inside)
		show_brush();
}

VA(0x005ea3f0, 0x73)
void t_map_window::t_impl::on_moving_adv_object(int object_id)
{
	if (s_mode == k_map_window_select && object_id == m_selected_object_id)
	{
		CClientDC dc(&m_window);

		draw_selection(dc);
	}
}

VA(0x005ea470, 0x5c)
void t_map_window::t_impl::on_rects_dirtied(std::vector<t_screen_rect> const& rects)
{
	std::vector<t_screen_rect>::const_iterator rect;

	for (rect = rects.begin(); rect != rects.end(); ++rect)
	{
		CRect windows_rect(rect->left, rect->top, rect->right, rect->bottom);

		m_window.InvalidateRect(&windows_rect, FALSE);
	}
}

// Objects on high ground reach above the upper edge of the map.
VA(0x005ea4d0, 0x97)
void t_map_window::t_impl::on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size)
{
	t_screen_point map_size = m_adventure_map.get_view_size();
	SCROLLINFO     info;

	info.cbSize = sizeof(info);
	info.fMask = SIF_ALL | SIF_DISABLENOSCROLL;
	info.nMin = 0;
	info.nMax = map_size.x - 1;
	info.nPage = size.x;
	info.nPos = pos.x;
	m_window.SetScrollInfo(SB_HORZ, &info);
	info.nMax = map_size.y + k_max_tile_height - 1;
	info.nPage = size.y;
	info.nPos = pos.y + k_max_tile_height;
	m_window.SetScrollInfo(SB_VERT, &info);
}

VA(0x005ea570, 0x198)
int t_map_window::t_impl::place_object(std::auto_ptr<t_editor_adv_object> object, t_map_point_2d const& pos)
{
	int                  level = m_renderer->get_view_level();
	t_footprint const&   footprint = object->get_footprint();
	t_level_map_point_2d level_pos(pos, level);
	int                  result;

	if (footprint.are_any_cells_flat())
	{
		int          height = find_best_height(m_adventure_map, *object, level_pos);
		t_height_map height_map = get_height_changes(m_adventure_map, *object, level_pos, height);

		result = m_doc_body.place_object(m_map_id, object, level_pos, level, height_map);
	}
	else
		result = m_doc_body.place_object(m_map_id, object, level_pos);

	return result;
}

VA(0x005ea710, 0x86)
void t_map_window::t_impl::select_object(int object_id)
{
	if (object_id != m_selected_object_id)
	{
		CClientDC dc(&m_window);

		if (m_selected_object_id != k_no_object)
			draw_selection(dc);
		m_selected_object_id = object_id;
		if (object_id != k_no_object)
			draw_selection(dc);
	}
}

VA(0x005ea7a0, 0x17c)
void t_map_window::t_impl::set_tool_tip_object(int object_id)
{
	if (object_id == m_tool_tip_object_id)
		return;
	if (object_id != k_no_object)
	{
		clear_tool_tip();

		CRect rect;

		m_window.GetClientRect(&rect);

		std::string text;

		m_adventure_map.get_editor_object(object_id).get_name().swap(text);
		if (m_tool_tip->AddTool(&m_window, text.c_str(), &rect, k_tool_tip_id))
			m_tool_tip_object_id = object_id;
	}
	else
		clear_tool_tip();
}

// Finds how high and how low each corner in the reach of the tool may go.
//
// The ground outside of the reach stays as it is. So a corner at the edge can be only one step
// (get_max_rise) higher or lower than its neighbors outside. A cut through the ground:
//
//    255 +               +-----------+
//        |              /   maximum   \              each corner further in may be
//        |             /               \             one step higher or lower
//        |  ----------+                 +----------   the ground outside
//        |             \               /
//        |              \   minimum   /
//      0 +               +-----------+
//                     |<--- reach --->|
//
// Along a tile that has to stay flat there is no step.
//
// FLAGGED FOR CLEANUP (accepted for 100%): the two loops at the end do the same in two shapes, one
// with `continue` and one with a nested test. In one shape only the order of the frame differs. See
// docs/cleanup/levers.editor.md.
VA(0x005ea920, 0xbdb)
void t_map_window::t_impl::begin_elevation_drag(t_screen_point const& point)
{
	int level = m_renderer->get_view_level();

	m_window.SetCapture();
	m_is_dragging = true;

	t_map_point_2d subtile;

	m_renderer->subtile_hit_test(m_renderer->clamp_to_map(point), subtile);

	t_map_point_2d tile_size(k_subtile_count, k_subtile_count);
	t_map_point_2d center_subtile(subtile + tile_size / 2);

	m_elevation_center = center_subtile >> k_subtile_shift;
	m_elevation_start_y = point.y;
	m_height_change = 0;
	m_doc_body.begin_change(m_map_id);
	if (s_max_elevation_distance == k_unlimited_elevation_distance)
		return;

	int         max_distance = get_max_elevation_distance_value();
	t_limit_map limit_map(m_elevation_center - t_map_point_2d(max_distance, max_distance),
	                      max_distance * 2 + 1);

	t_maximum_functor                                 maximum_functor(limit_map);
	t_indexed_heap<t_map_point_2d, t_maximum_functor> maximum_heap(maximum_functor);
	t_minimum_functor                                 minimum_functor(limit_map);
	t_indexed_heap<t_map_point_2d, t_minimum_functor> minimum_heap(minimum_functor);
	t_map_point_2d                                    offset;
	t_direction                                       direction;

	// The corners at the edge are bound to the ground outside.
	for (offset.column = -max_distance; offset.column <= max_distance; offset.column++)
	{
		for (offset.row = -max_distance; offset.row <= max_distance; offset.row++)
		{
			t_map_point_2d vertex(m_elevation_center + offset);

			if (!m_adventure_map.is_vertex_valid(vertex))
				continue;

			double distance = get_distance(offset);

			if (distance > max_distance || distance <= max_distance - 1.5)
				continue;

			bool edge = false;

			for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
			{
				t_map_point_2d direction_offset = get_direction_offset(direction);
				t_map_point_2d neighbor(vertex + direction_offset);

				if (m_adventure_map.is_vertex_valid(neighbor)
				    && get_distance(offset + direction_offset) > max_distance)
				{
					edge = true;
					break;
				}
			}
			if (!edge)
				continue;

			int maximum = k_max_vertex_height;
			int minimum = 0;

			for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
			{
				t_map_point_2d direction_offset = get_direction_offset(direction);
				t_map_point_2d neighbor = vertex + direction_offset;

				if (!m_adventure_map.is_vertex_valid(neighbor)
				    || get_distance(offset + direction_offset) <= max_distance)
					continue;

				t_level_map_point_2d neighbor_location(neighbor, level);
				int                  height = m_adventure_map.get_const_tile_vertex(neighbor_location).get_height();
				t_level_map_point_2d location(vertex, level);
				int                  max_rise = get_max_rise(m_adventure_map, location, direction);

				if (maximum > height + max_rise)
					maximum = height + max_rise;
				if (minimum < height - max_rise)
					minimum = height - max_rise;
			}

			t_limits& limits = limit_map.get(vertex);

			limits.maximum.height = maximum;
			limits.minimum.height = minimum;
			maximum_heap.push(vertex);
			minimum_heap.push(vertex);
		}
	}
	if (maximum_heap.empty())
	{
		int            size = m_adventure_map.get_size();
		int            center = size / 2;
		t_map_point_2d vertex(center, center);

		maximum_heap.push(vertex);
		minimum_heap.push(vertex);
	}
	do
	{
		t_map_point_2d vertex = maximum_heap.top();

		maximum_heap.pop();

		t_limit& limit = limit_map.get_maximum(vertex);
		t_cell&  cell = m_cells.get(t_level_map_point_2d(vertex, 0));

		cell.maximum = limit.height;
		limit.is_open = false;
		for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_map_point_2d direction_offset = get_direction_offset(direction);
			t_map_point_2d neighbor(vertex + direction_offset);

			if (!m_adventure_map.is_vertex_valid(neighbor))
				continue;

			t_map_point_2d neighbor_offset = neighbor - m_elevation_center;
			double         distance = get_distance(neighbor_offset);

			if (distance > max_distance)
				continue;

			t_limit& neighbor_limit = limit_map.get_maximum(neighbor);

			if (!neighbor_limit.is_open)
				continue;

			t_level_map_point_2d location(vertex, level);
			int                  max_rise = get_max_rise(m_adventure_map, location, direction);

			if (neighbor_limit.height > limit.height + max_rise)
			{
				neighbor_limit.height = limit.height + max_rise;
				if (neighbor_limit.heap_index == k_not_in_heap)
					maximum_heap.push(neighbor);
				else
					maximum_heap.update(neighbor);
			}
			else if (neighbor_limit.heap_index == k_not_in_heap)
				maximum_heap.push(neighbor);
		}
	} while (!maximum_heap.empty());
	do
	{
		t_map_point_2d vertex = minimum_heap.top();

		minimum_heap.pop();

		t_limit& limit = limit_map.get_minimum(vertex);
		t_cell&  cell = m_cells.get(t_level_map_point_2d(vertex, 0));

		cell.minimum = limit.height;
		limit.is_open = false;
		for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_map_point_2d direction_offset = get_direction_offset(direction);
			t_map_point_2d neighbor(vertex + direction_offset);

			if (m_adventure_map.is_vertex_valid(neighbor)
			    && get_distance(neighbor - m_elevation_center) <= max_distance)
			{
				t_limit& neighbor_limit = limit_map.get_minimum(neighbor);

				if (!neighbor_limit.is_open)
					continue;

				t_level_map_point_2d location(vertex, level);
				int                  max_rise = get_max_rise(m_adventure_map, location, direction);
				int                  height = limit.height - max_rise;

				if (neighbor_limit.height < height)
				{
					neighbor_limit.height = height;
					if (neighbor_limit.heap_index == k_not_in_heap)
						minimum_heap.push(neighbor);
					else
						minimum_heap.update(neighbor);
				}
				else if (neighbor_limit.heap_index == k_not_in_heap)
					minimum_heap.push(neighbor);
			}
		}
	} while (!minimum_heap.empty());
}

namespace
{
	VA(0x005eb500, 0x16)
	t_limit::t_limit(int new_height)
		: heap_index(k_not_in_heap), height(new_height), is_open(true)
	{
	}

	VA(0x005eb520, 0x1f)
	int t_limit_map::get_index(t_map_point_2d const& point) const
	{
		t_map_point_2d offset(point - m_start);

		return offset.column * m_width + offset.row;
	}
}

VA(0x005eb540, 0x96)
void t_map_window::t_impl::show_brush()
{
	m_is_brush_shown = true;

	CClientDC dc(&m_window);

	draw_brush(dc);
}

VA(0x005eb5e0, 0x96)
void t_map_window::t_impl::hide_brush()
{
	m_is_brush_shown = false;

	CClientDC dc(&m_window);

	draw_brush(dc);
}

namespace
{
	// Tells all viewers. They are copied first, because one of them may leave while it is told.
	template <class t_function>
	void notify(t_function function)
	{
		t_static_state_viewer_set const&               viewer_set = get_static_state_viewers();
		std::vector<t_map_window_static_state_viewer*> viewers(viewer_set.size());

		std::copy(viewer_set.begin(), viewer_set.end(), viewers.begin());
		std::for_each(viewers.begin(), viewers.end(), function);
	}

	template <void (t_map_window_static_state_viewer::*t_function)()>
	class t_static_state_functor
	{
	public:
		t_static_state_functor()
		{
		}

		void operator()(t_map_window_static_state_viewer* viewer) const
		{
			(viewer->*t_function)();
		}
	};

	template <class t_type, void (t_map_window_static_state_viewer::*t_function)(t_type, t_type)>
	class t_static_state_change_functor
	{
	public:
		t_static_state_change_functor(t_type old_value, t_type new_value)
			: m_old_value(old_value), m_new_value(new_value)
		{
		}

		void operator()(t_map_window_static_state_viewer* viewer) const
		{
			(viewer->*t_function)(m_old_value, m_new_value);
		}

	private:
		t_type m_old_value;
		t_type m_new_value;
	};

	template <class t_type>
	class t_static_state_value_functor
	{
	public:
		typedef void (t_map_window_static_state_viewer::*t_function)(t_type);

		t_static_state_value_functor(t_function function, t_type value)
			: m_function(function), m_value(value)
		{
		}

		void operator()(t_map_window_static_state_viewer* viewer) const
		{
			(viewer->*m_function)(m_value);
		}

	private:
		t_function m_function;
		t_type     m_value;
	};

	class t_terrain_type_functor
	{
	public:
		t_terrain_type_functor(t_terrain_type old_type, int old_subtype, t_terrain_type new_type, int new_subtype)
			: m_old_type(old_type), m_old_subtype(old_subtype), m_new_type(new_type), m_new_subtype(new_subtype)
		{
		}

		void operator()(t_map_window_static_state_viewer* viewer) const
		{
			viewer->on_terrain_type_changed(m_old_type, m_old_subtype, m_new_type, m_new_subtype);
		}

	private:
		t_terrain_type m_old_type;
		int            m_old_subtype;
		t_terrain_type m_new_type;
		int            m_new_subtype;
	};
}

// Each viewer handles only the changes it needs.
void t_map_window_static_state_viewer::on_brush_size_changed(int old_size, int new_size)
{
}

void t_map_window_static_state_viewer::on_elevation_brush_size_changed(int old_size, int new_size)
{
}

void t_map_window_static_state_viewer::on_enable_animation_changed(bool enable_animation)
{
}

void t_map_window_static_state_viewer::on_max_elevation_distance_changed(int old_distance, int new_distance)
{
}

void t_map_window_static_state_viewer::on_mode_changed(t_map_window_mode old_mode, t_map_window_mode new_mode)
{
}

void t_map_window_static_state_viewer::on_obstacle_brush_changed()
{
}

void t_map_window_static_state_viewer::on_obstacle_brush_erases_changed()
{
}

void t_map_window_static_state_viewer::on_player_changed(t_player_color old_player, t_player_color new_player)
{
}

void t_map_window_static_state_viewer::on_road_type_changed(t_road_type old_type, t_road_type new_type)
{
}

void t_map_window_static_state_viewer::on_rock_terrain_type_changed(t_rock_terrain_type old_type, t_rock_terrain_type new_type)
{
}

void t_map_window_static_state_viewer::on_terrain_type_changed(t_terrain_type old_type, int old_subtype,
                                                             t_terrain_type new_type, int new_subtype)
{
}

// Evidence: both calls in t_main_frame adjust this for the viewer base and preserve NULL.
// Taking the address of a reference in remove reverses the loads at 0x005eb767, so the argument is
// a pointer.
VA(0x005eb680, 0x91)
void t_map_window::add_static_state_viewer(t_map_window_static_state_viewer* viewer)
{
	get_static_state_viewers().insert(viewer);
}

VA(0x005eb720, 0x6)
bool t_map_window::get_enable_animation()
{
	return s_enable_animation;
}

VA(0x005eb730, 0x6)
t_map_window_mode t_map_window::get_mode()
{
	return s_mode;
}

VA(0x005eb740, 0x6)
t_obstacle_paint_brush const* t_map_window::get_obstacle_brush()
{
	return s_obstacle_brush;
}

VA(0x005eb750, 0x6)
t_player_color t_map_window::get_player()
{
	return s_player;
}

VA(0x005eb760, 0xff)
void t_map_window::remove_static_state_viewer(t_map_window_static_state_viewer* viewer)
{
	get_static_state_viewers().erase(viewer);
}

VA(0x005eb860, 0x7)
void t_map_window::set_adv_object_clipboard_format(UINT format)
{
	s_adv_object_clipboard_format = format;
}

// The square stays around the same middle.
VA(0x005eb870, 0x39d)
void t_map_window::set_brush_size(int size)
{
	if (size == s_brush_size)
		return;

	int                          old_size = s_brush_size;
	t_map_point_2d               old_tiles = get_brush_size(old_size);
	t_map_point_2d               new_tiles = get_brush_size(size);
	t_window_set const&          windows = get_windows();
	t_window_set::const_iterator window;

	for (window = windows.begin(); window != windows.end(); ++window)
	{
		t_impl& impl = *(*window)->m_impl;

		if (impl.m_is_brush_shown)
		{
			CClientDC dc(*window);

			impl.draw_brush(dc);
			impl.m_brush_pos -= (new_tiles - old_tiles) / 2;
		}
	}
	s_brush_size = size;
	for (window = windows.begin(); window != windows.end(); ++window)
	{
		t_impl& impl = *(*window)->m_impl;

		if (impl.m_is_brush_shown)
		{
			CClientDC dc(*window);

			impl.draw_brush(dc);
		}
	}
	notify(t_static_state_change_functor<int, &t_map_window_static_state_viewer::on_brush_size_changed>(old_size, size));
}

VA(0x005ebc10, 0x17)
void t_map_window::set_elevation_brush_size(int size)
{
	if (size == s_elevation_brush_size)
		return;

	int old_size = s_elevation_brush_size;

	s_elevation_brush_size = size;
	notify(t_static_state_change_functor<int, &t_map_window_static_state_viewer::on_elevation_brush_size_changed>(old_size,
	                                                                                                             size));
}

VA(0x005ebc30, 0x8e)
void t_map_window::set_enable_animation(bool enable_animation)
{
	if (enable_animation == s_enable_animation)
		return;

	t_window_set const&          windows = get_windows();
	t_window_set::const_iterator window;

	for (window = windows.begin(); window != windows.end(); ++window)
		(*window)->m_impl->m_renderer->enable_animation(enable_animation);
	s_enable_animation = enable_animation;
	notify(t_static_state_value_functor<bool>(&t_map_window_static_state_viewer::on_enable_animation_changed,
	                                          enable_animation));
}

VA(0x005ebcc0, 0x17)
void t_map_window::set_max_elevation_distance(int distance)
{
	if (distance == s_max_elevation_distance)
		return;

	int old_distance = s_max_elevation_distance;

	s_max_elevation_distance = distance;
	notify(t_static_state_change_functor<int, &t_map_window_static_state_viewer::on_max_elevation_distance_changed>(
		old_distance, distance));
}

VA(0x005ebce0, 0x21b)
void t_map_window::set_mode(t_map_window_mode mode)
{
	if (mode == s_mode)
		return;

	t_map_window_mode            old_mode = s_mode;

	s_mode = mode;

	t_window_set const&          windows = get_windows();
	t_window_set::const_iterator window;

	for (window = windows.begin(); window != windows.end(); ++window)
		(*window)->m_impl->on_mode_changed(old_mode, mode);
	notify(t_static_state_change_functor<t_map_window_mode, &t_map_window_static_state_viewer::on_mode_changed>(old_mode,
	                                                                                                           mode));
}

VA(0x005ebf00, 0x87)
void t_map_window::set_obstacle_brush(t_obstacle_paint_brush const* brush)
{
	s_obstacle_brush = brush;

	t_internal_map_list&          list = get_internal_map_list();
	t_internal_map_list::iterator entry;

	for (entry = list.begin(); entry != list.end(); entry++)
		entry->second->refresh();
	notify(t_static_state_functor<&t_map_window_static_state_viewer::on_obstacle_brush_changed>());
}

VA(0x005ebf90, 0x1b)
void t_map_window::set_obstacle_brush_erases(bool erases)
{
	if (erases == s_obstacle_brush_erases)
		return;
	s_obstacle_brush_erases = erases;
	notify(t_static_state_functor<&t_map_window_static_state_viewer::on_obstacle_brush_erases_changed>());
}

VA(0x005ebfb0, 0x17)
void t_map_window::set_player(t_player_color player)
{
	if (player == s_player)
		return;

	t_player_color old_player = s_player;

	s_player = player;
	notify(t_static_state_change_functor<t_player_color, &t_map_window_static_state_viewer::on_player_changed>(old_player,
	                                                                                                          player));
}

VA(0x005ebfd0, 0x17)
void t_map_window::set_road_type(t_road_type type)
{
	if (type == s_road_type)
		return;

	t_road_type old_type = s_road_type;

	s_road_type = type;
	notify(t_static_state_change_functor<t_road_type, &t_map_window_static_state_viewer::on_road_type_changed>(old_type,
	                                                                                                          type));
}

VA(0x005ebff0, 0x17)
void t_map_window::set_rock_terrain_type(t_rock_terrain_type type)
{
	if (type == s_rock_terrain_type)
		return;

	t_rock_terrain_type old_type = s_rock_terrain_type;

	s_rock_terrain_type = type;
	notify(t_static_state_change_functor<t_rock_terrain_type,
	                                     &t_map_window_static_state_viewer::on_rock_terrain_type_changed>(old_type, type));
}

VA(0x005ec010, 0x39)
void t_map_window::set_terrain_type(t_terrain_type type, int subtype)
{
	if (type == s_terrain_type && subtype == s_terrain_subtype)
		return;

	t_terrain_type old_type = s_terrain_type;
	int            old_subtype = s_terrain_subtype;

	s_terrain_type = type;
	s_terrain_subtype = subtype;
	notify(t_terrain_type_functor(old_type, old_subtype, type, subtype));
}

BEGIN_MESSAGE_MAP(t_map_window, CWnd)
	ON_COMMAND(ID_VIEW_TILE_GRID, OnViewTileGrid)
	ON_WM_SIZE()
	ON_WM_PAINT()
	ON_WM_HSCROLL()
	ON_WM_VSCROLL()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_KEYDOWN()
	ON_WM_WINDOWPOSCHANGING()
	ON_UPDATE_COMMAND_UI(ID_VIEW_TILE_GRID, OnUpdateViewTileGrid)
	ON_COMMAND(ID_VIEW_UNDERGROUND, OnViewUnderground)
	ON_UPDATE_COMMAND_UI(ID_VIEW_UNDERGROUND, OnUpdateViewUnderground)
	ON_COMMAND(ID_EDIT_DELETE, OnEditDelete)
	ON_UPDATE_COMMAND_UI(ID_EDIT_DELETE, OnUpdateEditDelete)
	ON_WM_CONTEXTMENU()
	ON_WM_RBUTTONDOWN()
	ON_WM_LBUTTONDBLCLK()
	ON_COMMAND(ID_EDIT_PROPERTIES, OnEditProperties)
	ON_UPDATE_COMMAND_UI(ID_EDIT_PROPERTIES, OnUpdateEditProperties)
	ON_WM_CAPTURECHANGED()
	ON_COMMAND(ID_VIEW_PASSABILITY, OnViewPassability)
	ON_UPDATE_COMMAND_UI(ID_VIEW_PASSABILITY, OnUpdateViewPassability)
	ON_COMMAND(ID_EDIT_CUT, OnEditCut)
	ON_UPDATE_COMMAND_UI(ID_EDIT_CUT, OnUpdateEditCut)
	ON_COMMAND(ID_EDIT_COPY, OnEditCopy)
	ON_UPDATE_COMMAND_UI(ID_EDIT_COPY, OnUpdateEditCopy)
	ON_COMMAND(ID_EDIT_PASTE, OnEditPaste)
	ON_UPDATE_COMMAND_UI(ID_EDIT_PASTE, OnUpdateEditPaste)
	ON_COMMAND(ID_PASTE_OBJECT, OnPasteObject)
END_MESSAGE_MAP()

VA(0x005ec060, 0x229)
t_map_window::t_map_window(CWnd* parent, t_campaign_doc_body& doc_body, int map_id, t_map_window_client& client,
                           int minimized_count)
	: m_impl(new t_impl(*this, doc_body, map_id, client, minimized_count))
{
	static CString const s_class_string = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(NULL, IDC_ARROW));

	if (!CreateEx(WS_EX_CLIENTEDGE, s_class_string, NULL, WS_CHILD | WS_VISIBLE | WS_HSCROLL | WS_VSCROLL,
	              CRect(0, 0, 0, 0), parent, 0))
		throw t_constructor_failure<t_map_window>();

	t_impl& impl = *m_impl;

	if (!impl.m_tool_tip->Create(this))
		throw t_constructor_failure<t_map_window>();
	impl.m_drop_target.reset(new map_window_details::t_drop_target(this));
}

VA(0x005ec420, 0x70)
t_map_window::~t_map_window()
{
}

VA(0x005ec490, 0x10)
void t_map_window::center_on_object(int const& object_id)
{
	m_impl->center_on_object(object_id);
}

VA(0x005ec4a0, 0xb)
int t_map_window::get_view_level() const
{
	return m_impl->m_renderer->get_view_level();
}

VA(0x005ec4b0, 0x4f)
t_screen_rect t_map_window::get_view_rect() const
{
	t_impl&         impl = *m_impl;
	t_map_renderer& renderer = *impl.m_renderer;

	return t_screen_rect(renderer.get_view_pos(), renderer.get_view_size());
}

VA(0x005ec500, 0x7)
int t_map_window::get_selected_object_id() const
{
	return m_impl->m_selected_object_id;
}

VA(0x005ec510, 0x21)
void t_map_window::move_view(t_screen_point const& pos)
{
	m_impl->m_renderer->move_view(pos);
	UpdateWindow();
}

// A window that nobody sees keeps no picture.
VA(0x005ec540, 0x9c)
void t_map_window::on_minimize()
{
	t_impl& impl = *m_impl;

	if (impl.m_minimized_count++ == 0)
	{
		impl.m_renderer->move_view(impl.m_renderer->get_view_pos(), t_screen_point(0, 0));
		impl.m_back_buffer = NULL;
	}
	t_minimization_noticer::on_minimize();
}

VA(0x005ec5e0, 0x6f)
void t_map_window::on_restore()
{
	t_minimization_noticer::on_restore();

	t_impl& impl = *m_impl;

	if (--impl.m_minimized_count == 0)
	{
		CRect rect;

		GetClientRect(&rect);
		impl.m_renderer->move_view(impl.m_renderer->get_view_pos(), t_screen_point(rect.Width(), rect.Height()));
		UpdateWindow();
	}
}

VA(0x005ec650, 0x85)
void t_map_window::resize_view(t_screen_point const& pos, t_screen_point const& size)
{
	t_impl& impl = *m_impl;

	if (impl.m_minimized_count > 0)
		return;
	impl.m_renderer->move_view(pos, size);
	if (size.x > 0 && size.y > 0)
		UpdateWindow();
	else
		impl.m_back_buffer = NULL;
}

VA(0x005ec6e0, 0x13)
void t_map_window::set_num_levels(int num_levels)
{
	m_impl->m_renderer->set_num_levels(num_levels);
}

VA(0x005ec700, 0x21)
void t_map_window::set_view_level(int level)
{
	m_impl->m_renderer->set_view_level(level);
	UpdateWindow();
}

VA(0x005ec730, 0x12)
void t_map_window::select_object(int const& object_id)
{
	m_impl->select_object(object_id);
}

VA(0x005ec750, 0xc5)
void t_map_window::OnSize(UINT nType, int cx, int cy)
{
	t_impl&        impl = *m_impl;
	t_screen_point map_size = impl.m_adventure_map.get_view_size();
	t_screen_point pos = impl.m_renderer->get_view_pos();
	t_screen_point size(cx, cy);

	if (size.x >= map_size.x)
		pos.x = 0;
	else if (pos.x + size.x > map_size.x)
		pos.x = map_size.x - size.x;
	if (size.y >= map_size.y)
		pos.y = 0;
	else if (pos.y + size.y > map_size.y)
		pos.y = map_size.y - size.y;
	impl.m_client.on_view_resized(*this, pos, size);
	if (impl.m_tool_tip_object_id != k_no_object)
		impl.m_tool_tip->SetToolRect(this, k_tool_tip_id, &CRect(0, 0, cx, cy));
}

namespace
{
	// Send one rectangle of the back buffer to the window.
	//
	// Evidence: all three copies to the window call CDC::BitBlt at 0x5ed0a0. The copies
	// to and from the saved background expand BitBlt in the caller.
	inline void copy_rect(CDC& dc, CDC& memory_dc, t_screen_rect const& rect)
	{
		dc.BitBlt(rect.left, rect.top, rect.width(), rect.height(), &memory_dc, rect.left, rect.top, SRCCOPY);
	}
}

// Evidence: the scope of the clip's box is shown by the frame, as in move_brush.
VA(0x005ec820, 0x872)
void t_map_window::OnPaint()
{
	t_impl& impl = *m_impl;

	if (impl.m_back_buffer.get() == NULL)
	{
		CPaintDC dc(this);

		return;
	}

	CRgn region;

	if (region.CreateRectRgn(0, 0, 0, 0))
	{
		int type = GetUpdateRgn(&region);

		if (type != NULLREGION && type != ERROR)
		{
			int               size = region.GetRegionData(NULL, 0);
			std::vector<char> buffer(size);
			RGNDATA*          data = reinterpret_cast<RGNDATA*>(buffer.begin());
			unsigned int      i;

			data->rdh.dwSize = sizeof(data->rdh);
			region.GetRegionData(data, size);

			RECT const* rects = reinterpret_cast<RECT const*>(data->Buffer);

			i = 0;
			do
			{
				impl.m_renderer->update(to_screen_rect(rects[i]));
				i++;
			} while (i < data->rdh.nCount);

			CPaintDC      dc(this);
			t_screen_rect clip;

			{
				CRect clip_box;

				dc.GetClipBox(&clip_box);
				clip = to_screen_rect(clip_box);
			}

			CDC memory_dc;

			memory_dc.CreateCompatibleDC(&dc);

			t_dc_selection<CBitmap> selection(memory_dc, impl.m_back_buffer.get());

			if (impl.m_selected_object_id != k_no_object)
				impl.draw_selection(memory_dc);
			if (impl.m_is_brush_shown)
				impl.draw_brush(memory_dc, clip);
			i = 0;
			do
			{
				t_screen_rect rect = to_screen_rect(rects[i]);

				if (impl.m_drag_data.get() == NULL)
					copy_rect(dc, memory_dc, rect);
				else
				{
					t_screen_point position = impl.get_drag_screen_pos(impl.m_drag_pos);
					t_screen_rect  object_rect = impl.m_drag_data->object->get_rect() + position;

					if (!intersect(object_rect, rect))
						copy_rect(dc, memory_dc, rect);
					else
					{
						// The object is drawn only for this moment, so what is below it
						// has to come back.
						t_screen_rect                     area = intersection(object_rect, rect);
						t_mfc_dib_section<unsigned short> saved(area.width(), area.height());
						CDC                               saved_dc;

						saved_dc.CreateCompatibleDC(&memory_dc);

						t_dc_selection<CBitmap> saved_selection(saved_dc, &saved);

						saved_dc.BitBlt(0, 0, area.width(), area.height(), &memory_dc, area.left, area.top, SRCCOPY);

						// Dead in retail (never used): the editor computes this rectangle twice.
						//
						// Evidence: the subtraction at 0x5ece08 and the one at 0x5ece34
						// write separate rectangles. Only the latter reaches draw_to.
						t_screen_rect source_rect = area - position;

						impl.m_drag_data->object->draw_to(0, area - position, *impl.m_back_buffer, position);
						copy_rect(dc, memory_dc, rect);
						memory_dc.BitBlt(area.left, area.top, area.width(), area.height(), &saved_dc, 0, 0, SRCCOPY);
					}
				}
				i++;
			} while (i < data->rdh.nCount);
			if (impl.m_is_brush_shown)
				impl.draw_brush(memory_dc, clip);
			if (impl.m_selected_object_id != k_no_object)
				impl.draw_selection(memory_dc);
		}
		else
			CPaintDC dc(this);
	}
}

VA(0x005ed0e0, 0x148)
void t_map_window::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	t_impl&        impl = *m_impl;
	t_screen_point pos = impl.m_renderer->get_view_pos();
	SCROLLINFO     info;
	int            new_x;

	info.cbSize = sizeof(info);
	GetScrollInfo(SB_HORZ, &info, SIF_PAGE);

	t_screen_point map_size = impl.m_adventure_map.get_view_size();

	int page = info.nPage;

	switch (nSBCode)
	{
	case SB_LINELEFT:
		new_x = pos.x - k_scroll_step;
		if (new_x < 0)
			new_x = 0;
		break;
	case SB_LINERIGHT:
		new_x = pos.x + k_scroll_step;
		if (new_x > map_size.x - page)
			new_x = map_size.x - page;
		break;
	case SB_PAGELEFT:
		new_x = pos.x - page;
		if (new_x < 0)
			new_x = 0;
		break;
	case SB_PAGERIGHT:
		new_x = pos.x + page;
		if (new_x > map_size.x - page)
			new_x = map_size.x - page;
		break;
	case SB_LEFT:
		new_x = 0;
		break;
	case SB_RIGHT:
		new_x = map_size.x - page;
		break;
	case SB_THUMBPOSITION:
	case SB_THUMBTRACK:
		new_x = nPos;
		break;
	default:
		return;
	}
	if (new_x != pos.x)
		impl.scroll_to(t_screen_point(new_x, pos.y));
}

VA(0x005ed230, 0x150)
void t_map_window::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	t_impl&        impl = *m_impl;
	t_screen_point pos = impl.m_renderer->get_view_pos();
	SCROLLINFO     info;
	int            new_y;

	info.cbSize = sizeof(info);
	GetScrollInfo(SB_VERT, &info, SIF_PAGE);

	t_screen_point map_size = impl.m_adventure_map.get_view_size();

	int page = info.nPage;

	switch (nSBCode)
	{
	case SB_LINEUP:
		new_y = pos.y - k_scroll_step;
		if (new_y < -k_max_tile_height)
			new_y = -k_max_tile_height;
		break;
	case SB_LINEDOWN:
		new_y = pos.y + k_scroll_step;
		if (new_y > map_size.y - page)
			new_y = map_size.y - page;
		break;
	case SB_PAGEUP:
		new_y = pos.y - page;
		if (new_y < -k_max_tile_height)
			new_y = -k_max_tile_height;
		break;
	case SB_PAGEDOWN:
		new_y = pos.y + page;
		if (new_y > map_size.y - page)
			new_y = map_size.y - page;
		break;
	case SB_TOP:
		new_y = -k_max_tile_height;
		break;
	case SB_BOTTOM:
		new_y = map_size.y - page;
		break;
	case SB_THUMBPOSITION:
	case SB_THUMBTRACK:
		new_y = int(nPos) - k_max_tile_height;
		break;
	default:
		return;
	}
	if (new_y != pos.y)
		impl.scroll_to(t_screen_point(pos.x, new_y));
}

void t_map_window::t_impl::on_mouse_entered()
{
	m_is_mouse_inside = true;
	resume_idle_processing();

	static t_mode_set const& s_brush_modes = get_brush_modes();

	if (s_brush_modes[s_mode])
		show_brush();
}

VA(0x005ed380, 0x4d2)
void t_map_window::OnMouseMove(UINT nFlags, CPoint point)
{
	t_impl&        impl = *m_impl;
	t_screen_point pos(point.x, point.y);

	if (!impl.m_is_mouse_inside)
		impl.on_mouse_entered();

	t_map_point_2d tile;
	bool           is_on_map = impl.m_renderer->tile_hit_test(pos, tile);

	if (!is_on_map)
	{
		if (impl.m_is_mouse_on_map)
			impl.m_client.on_mouse_left(*this);
	}
	else if (!impl.m_is_mouse_on_map || tile != impl.m_mouse_tile)
		impl.m_client.on_mouse_at(*this, tile);
	impl.m_is_mouse_on_map = is_on_map;
	impl.m_mouse_tile = tile;

	static t_mode_set const& s_brush_modes = get_brush_modes();

	if (s_brush_modes[s_mode])
	{
		if (impl.m_is_brush_shown)
		{
			CRect rect;

			GetClientRect(&rect);
			if (pos.x < rect.left)
				pos.x = rect.left;
			else if (pos.x >= rect.right)
				pos.x = rect.right - 1;
			if (pos.y < rect.top)
				pos.y = rect.top;
			else if (pos.y >= rect.bottom)
				pos.y = rect.bottom - 1;

			t_map_point_2d brush_pos = impl.get_brush_pos(pos);

			if (brush_pos != impl.m_brush_pos)
			{
				impl.move_brush(brush_pos);
				if (impl.m_is_dragging)
					impl.paint();
			}
		}
	}
	else
	{
		switch (s_mode)
		{
		case k_map_window_elevation:
			if (impl.m_is_dragging)
				impl.drag_elevation(point.y);
			break;
		case k_map_window_select:
			impl.set_tool_tip_object(
				impl.m_renderer->adv_object_hit_test(pos, t_is_system_object_func(impl.m_adventure_map)));
			break;
		}
	}
	if (nFlags == MK_SHIFT)
	{
		t_screen_point new_pos = impl.m_renderer->get_view_pos() - (pos - impl.m_last_mouse_pos);

		if (new_pos.x < 0)
			new_pos.x = 0;
		if (new_pos.x > impl.m_adventure_map.get_view_size().x - get_view_rect().width())
			new_pos.x = impl.m_adventure_map.get_view_size().x - get_view_rect().width();
		if (new_pos.y < -k_max_tile_height)
			new_pos.y = -k_max_tile_height;
		if (new_pos.y > impl.m_adventure_map.get_view_size().y - get_view_rect().height())
			new_pos.y = impl.m_adventure_map.get_view_size().y - get_view_rect().height();
		impl.scroll_to(new_pos);
	}
	impl.m_last_mouse_pos = pos;
}

VA(0x005ed860, 0x480)
void t_map_window::OnLButtonDown(UINT nFlags, CPoint point)
{
	t_impl& impl = *m_impl;
	UINT    message = k_message_map_deactivated;

	SetFocus();

	static t_mode_set const& s_brush_modes = get_brush_modes();

	if (s_brush_modes[s_mode])
	{
		if (impl.m_is_brush_shown)
		{
			SetCapture();
			impl.m_is_dragging = true;
			impl.m_doc_body.begin_change(impl.m_map_id);
			impl.paint();
		}
	}
	else
	{
		switch (s_mode)
		{
		case k_map_window_elevation:
			impl.begin_elevation_drag(t_screen_point(point.x, point.y));
			break;
		case k_map_window_select:
		{
			impl.select_object(impl.get_object_at(t_screen_point(point.x, point.y)));
			if (impl.m_selected_object_id != k_no_object)
			{
				int                        object_id = impl.m_selected_object_id;
				std::auto_ptr<t_drag_data> data(new t_drag_data);

				data->object.reset(
					dynamic_cast<t_editor_adv_object*>(impl.m_adventure_map.get_object(object_id).clone().release()));
				data->source_map = &impl.m_adventure_map;

				t_screen_point position
					= impl.m_adventure_map.get_screen_point(impl.m_adventure_map.get_object_pos(object_id))
					  - impl.m_renderer->get_view_pos();

				position.y -= impl.m_adventure_map.get_object_height(object_id);
				data->offset = t_screen_point(point.x, point.y) - position;

				t_adv_object_data_source source(data);

				if (source.DoDragDrop(DROPEFFECT_COPY | DROPEFFECT_MOVE) & DROPEFFECT_MOVE)
				{
					t_owned_ptr<t_level_map_point_2d> drop_pos(impl.m_map_data->second->remove_drop_pos());

					if (drop_pos.get() != NULL)
						impl.move_object(object_id, *drop_pos);
					else
						impl.m_doc_body.remove_object(impl.m_map_id, object_id);
				}
				message = k_message_map_activated;
			}
			break;
		}
		}
	}
	GetParentOwner()->SendMessage(message);
}

VA(0x005edd00, 0x25)
void t_map_window::OnLButtonDblClk(UINT nFlags, CPoint point)
{
	if (s_mode == k_map_window_select && m_impl->m_selected_object_id != k_no_object)
		m_impl->m_doc_body.edit_object(this, m_impl->m_map_id, m_impl->m_selected_object_id);
}

VA(0x005edd30, 0x47)
void t_map_window::OnRButtonDown(UINT nFlags, CPoint point)
{
	SetFocus();
	if (s_mode == k_map_window_select)
	{
		t_impl&        impl = *m_impl;
		t_screen_point pos(point.x, point.y);

		impl.select_object(impl.get_object_at(pos));
	}
}

VA(0x005edd80, 0x129)
void t_map_window::OnLButtonUp(UINT nFlags, CPoint point)
{
	t_impl& impl = *m_impl;

	static t_mode_set const& s_brush_modes = get_brush_modes();

	if (s_brush_modes[s_mode])
	{
		if (impl.m_is_dragging && GetCapture() == this)
			ReleaseCapture();
	}
	else if (s_mode == k_map_window_elevation)
	{
		if (impl.m_is_dragging)
		{
			impl.drag_elevation(point.y);
			if (GetCapture() == this)
				ReleaseCapture();
		}
	}
}

inline void t_map_window::t_impl::end_elevation_drag()
{
	m_stamp++;
	m_change_stamp = 0;
	m_is_dragging = false;
	m_doc_body.end_change(m_map_id);
}

VA(0x005edeb0, 0x112)
void t_map_window::OnCaptureChanged(CWnd* pWnd)
{
	t_impl& impl = *m_impl;

	static t_mode_set const& s_brush_modes = get_brush_modes();

	if (s_brush_modes[s_mode])
	{
		if (impl.m_is_dragging)
		{
			impl.m_is_dragging = false;
			impl.m_doc_body.end_change(impl.m_map_id);
		}
	}
	else if (s_mode == k_map_window_elevation)
	{
		if (impl.m_is_dragging)
			impl.end_elevation_drag();
	}
}

VA(0x005edfd0, 0x3b)
void t_map_window::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	if (s_mode != k_map_window_select)
		return;
	switch (nChar)
	{
	case VK_DELETE:
		OnEditDelete();
		break;
	case VK_RETURN:
		if (m_impl->m_selected_object_id != k_no_object)
			m_impl->m_doc_body.edit_object(this, m_impl->m_map_id, m_impl->m_selected_object_id);
		break;
	}
}

// The window does not become larger than the map.
VA(0x005ee010, 0x9a)
void t_map_window::OnWindowPosChanging(WINDOWPOS* lpwndpos)
{
	CWnd::OnWindowPosChanging(lpwndpos);

	t_screen_point size = m_impl->m_adventure_map.get_view_size();
	CRect rect(0, 0, size.x + ::GetSystemMetrics(SM_CXVSCROLL), size.y + ::GetSystemMetrics(SM_CYHSCROLL));

	::AdjustWindowRectEx(&rect, GetStyle(), FALSE, GetExStyle());

	int width = rect.Width();
	int height = rect.Height();

	if (lpwndpos->cx > width)
		lpwndpos->cx = width;
	if (lpwndpos->cy > height)
		lpwndpos->cy = height;
}

VA(0x005ee0b0, 0x1d)
void t_map_window::OnViewTileGrid()
{
	t_map_renderer& renderer = *m_impl->m_renderer;

	renderer.set_view_grid(!renderer.get_view_grid());
}

VA(0x005ee0d0, 0x23)
void t_map_window::OnUpdateViewTileGrid(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_impl->m_renderer->get_view_grid());
}

VA(0x005ee100, 0x33)
void t_map_window::OnViewUnderground()
{
	t_impl& impl = *m_impl;

	if (impl.m_adventure_map.get_num_levels() > 1)
		impl.m_client.on_view_level_changed(*this, impl.m_renderer->get_view_level() == k_map_level_surface);
}

VA(0x005ee140, 0x3d)
void t_map_window::OnUpdateViewUnderground(CCmdUI* pCmdUI)
{
	t_impl& impl = *m_impl;

	pCmdUI->Enable(impl.m_adventure_map.get_num_levels() > 1);
	pCmdUI->SetCheck(impl.m_renderer->get_view_level() != k_map_level_surface);
}

VA(0x005ee180, 0x1d)
void t_map_window::OnViewPassability()
{
	t_map_renderer& renderer = *m_impl->m_renderer;

	renderer.set_view_passability(!renderer.get_view_passability());
}

VA(0x005ee1a0, 0x23)
void t_map_window::OnUpdateViewPassability(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_impl->m_renderer->get_view_passability());
}

VA(0x005ee1d0, 0x46)
void t_map_window::OnEditDelete()
{
	t_impl& impl = *m_impl;

	if (impl.m_selected_object_id != k_no_object)
		impl.m_doc_body.remove_object(impl.m_map_id, impl.m_selected_object_id);
}

VA(0x005ee220, 0x1a)
void t_map_window::OnEditProperties()
{
	if (m_impl->m_selected_object_id != k_no_object)
		m_impl->m_doc_body.edit_object(this, m_impl->m_map_id, m_impl->m_selected_object_id);
}

VA(0x005ee240, 0x1c)
void t_map_window::OnUpdateEditDelete(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(m_impl->m_selected_object_id != k_no_object);
}

void t_map_window::OnUpdateEditProperties(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(m_impl->m_selected_object_id != k_no_object);
}

VA(0x005ee260, 0x59)
void t_map_window::OnContextMenu(CWnd* pWnd, CPoint point)
{
	if (m_impl->m_selected_object_id != k_no_object)
		track_adv_object_menu(*GetTopLevelFrame(), point);
}

VA(0x005ee2c0, 0x5d)
BOOL t_map_window::PreTranslateMessage(MSG* pMsg)
{
	switch (pMsg->message)
	{
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
	case WM_MOUSEMOVE:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
		m_impl->m_tool_tip->RelayEvent(pMsg);
		break;
	}
	return CWnd::PreTranslateMessage(pMsg);
}

VA(0x005ee320, 0x7f)
void t_map_window::OnEditCut()
{
	t_impl&                    impl = *m_impl;
	t_editor_adv_object const* object
		= dynamic_cast<t_editor_adv_object const*>(&impl.m_adventure_map.get_object(impl.m_selected_object_id));

	if (object != NULL && copy_to_clipboard(impl.m_window, *object, s_adv_object_clipboard_format))
		impl.m_doc_body.remove_object(impl.m_map_id, impl.m_selected_object_id);
}

VA(0x005ee3a0, 0x3e)
void t_map_window::OnEditCopy()
{
	t_impl&                    impl = *m_impl;
	t_editor_adv_object const* object
		= dynamic_cast<t_editor_adv_object const*>(&impl.m_adventure_map.get_object(impl.m_selected_object_id));

	if (object != NULL)
		copy_to_clipboard(impl.m_window, *object, s_adv_object_clipboard_format);
}

void t_map_window::OnUpdateEditCut(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(supports_object_clipboard() && m_impl->m_selected_object_id != k_no_object);
}

VA(0x005ee3e0, 0x37)
void t_map_window::OnUpdateEditCopy(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(supports_object_clipboard() && m_impl->m_selected_object_id != k_no_object);
}

VA(0x005ee420, 0x2b)
void t_map_window::OnEditPaste()
{
	MSG const& message = *GetCurrentMessage();

	m_impl->paste(false, message.pt);
}

VA(0x005ee450, 0x1f)
void t_map_window::OnUpdateEditPaste(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(m_impl->can_paste());
}

VA(0x005ee470, 0x2b)
void t_map_window::OnPasteObject()
{
	MSG const& message = *GetCurrentMessage();

	m_impl->paste(true, message.pt);
}

VA(0x005ee4a0, 0x40)
std::map<t_map_point_2d, int> t_map_window::get_height_changes(t_editor_adventure_map const& adventure_map,
                                                               t_editor_adv_object const&    object,
                                                               t_level_map_point_2d const&   pos) const
{
	return m_impl->get_height_changes(adventure_map, object, pos, m_impl->find_best_height(adventure_map, object, pos));
}
