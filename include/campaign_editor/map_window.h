// A view of a map, and the tools that change the map in it. All windows of the editor use the same
// tool with the same options, so these are static.
//
// Evidence: the names of the classes are in the type information. The names of the functions are
// ours. The static functions, the members and the functions of the viewer stand in the executable
// in the order of the alphabet each, and the names here keep to that, but for
// get_selected_object_id and select_object.
#ifndef MAP_WINDOW_H
#define MAP_WINDOW_H

#include <map>

#include "campaign_doc.h"
#include "editor_adventure_map.h"
#include "adv_map_point.h"
#include "minimization_noticer.h"
#include "owned_ptr.h"
#include "player_color.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "terrain.h"
#include "terrain_type.h"

class t_editor_adv_object;
class t_map_window;
class t_obstacle_paint_brush;

namespace map_window_details
{
	// Each source that includes this header constructs one, so the set of the viewers exists
	// before anything uses it.
	class t_initializer
	{
	public:
		t_initializer();
	};

	static t_initializer s_initializer;

	class t_drop_target;
	class t_internal_map_data;
}

class t_map_window_client
{
public:
	virtual void on_mouse_at(t_map_window& window, t_map_point_2d const& point) = 0;
	virtual void on_mouse_left(t_map_window& window) = 0;
	virtual void on_view_moved(t_map_window& window, t_screen_point const& pos) = 0;
	virtual void on_view_resized(t_map_window& window, t_screen_point const& pos, t_screen_point const& size) = 0;
	virtual void on_view_level_changed(t_map_window& window, int level) = 0;

protected:
	~t_map_window_client()
	{
	}
}; // SIZE(t_map_window_client, 0x4)

enum t_map_window_mode
{
	k_map_window_select,
	k_map_window_erase,
	k_map_window_terrain,
	k_map_window_road,
	k_map_window_rock_terrain,
	k_map_window_elevation,
	k_map_window_obstacles,
	k_map_window_mode_count
};

// The brush and distance sliders index separate tables in the map window.
int const k_max_elevation_brush_size = 3;
int const k_unlimited_elevation_distance = 4;

// Learns when a tool or one of its options is chosen.
class t_map_window_static_state_viewer
{
public:
	virtual void on_brush_size_changed(int old_size, int new_size);
	virtual void on_elevation_brush_size_changed(int old_size, int new_size);
	virtual void on_enable_animation_changed(bool enable_animation);
	virtual void on_max_elevation_distance_changed(int old_distance, int new_distance);
	virtual void on_mode_changed(t_map_window_mode old_mode, t_map_window_mode new_mode);
	virtual void on_obstacle_brush_changed();
	virtual void on_obstacle_brush_erases_changed();
	virtual void on_player_changed(t_player_color old_player, t_player_color new_player);
	virtual void on_road_type_changed(t_road_type old_type, t_road_type new_type);
	virtual void on_rock_terrain_type_changed(t_rock_terrain_type old_type, t_rock_terrain_type new_type);
	virtual void on_terrain_type_changed(t_terrain_type old_type, int old_subtype, t_terrain_type new_type,
	                                     int new_subtype);

protected:
	~t_map_window_static_state_viewer()
	{
	}
}; // SIZE(t_map_window_static_state_viewer, 0x4)

class t_map_window : public CWnd, public t_minimization_noticer
{
public:
	class t_impl; // only the source knows it

	t_map_window(CWnd* parent, t_campaign_doc_body& doc_body, int map_id, t_map_window_client& client,
	             int minimized_count); // throw( t_constructor_failure<t_map_window> )
	virtual ~t_map_window();

	static void add_static_state_viewer(t_map_window_static_state_viewer* viewer);
	static bool get_enable_animation();
	static t_map_window_mode             get_mode();
	static t_obstacle_paint_brush const* get_obstacle_brush(); // null for none
	static t_player_color                get_player();         // that owns the objects that are placed
	static void                          remove_static_state_viewer(t_map_window_static_state_viewer* viewer);
	static void                          set_adv_object_clipboard_format(UINT format);
	static void                          set_brush_size(int size);
	static void                          set_elevation_brush_size(int size);
	static void                          set_enable_animation(bool enable_animation);
	static void                          set_max_elevation_distance(int distance);
	static void                          set_mode(t_map_window_mode mode);
	static void                          set_obstacle_brush(t_obstacle_paint_brush const* brush);
	static void                          set_obstacle_brush_erases(bool erases);
	static void                          set_player(t_player_color player);
	static void                          set_road_type(t_road_type type);
	static void                          set_rock_terrain_type(t_rock_terrain_type type);
	static void                          set_terrain_type(t_terrain_type type, int subtype);

	void          center_on_object(int const& object_id);
	int           get_view_level() const;
	t_screen_rect get_view_rect() const;
	int           get_selected_object_id() const; // k_no_object for none
	void          move_view(t_screen_point const& pos);
	virtual void  on_minimize();
	virtual void  on_restore();
	void          resize_view(t_screen_point const& pos, t_screen_point const& size);
	void          set_num_levels(int num_levels);
	void          set_view_level(int level);
	void          select_object(int const& object_id);
	// How the ground has to change under an object that is placed there.
	std::map<t_map_point_2d, int> get_height_changes(t_editor_adventure_map const& adventure_map,
	                                                 t_editor_adv_object const& object, t_level_map_point_2d const& pos) const;

	virtual BOOL PreTranslateMessage(MSG* pMsg);

protected:
	afx_msg void OnCaptureChanged(CWnd* pWnd);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnEditCopy();
	afx_msg void OnEditCut();
	afx_msg void OnEditDelete();
	afx_msg void OnEditPaste();
	afx_msg void OnEditProperties();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnPaint();
	afx_msg void OnPasteObject();
	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnUpdateEditCopy(CCmdUI* pCmdUI);
	afx_msg void OnUpdateEditCut(CCmdUI* pCmdUI);
	afx_msg void OnUpdateEditDelete(CCmdUI* pCmdUI);
	afx_msg void OnUpdateEditPaste(CCmdUI* pCmdUI);
	afx_msg void OnUpdateEditProperties(CCmdUI* pCmdUI);
	afx_msg void OnUpdateViewPassability(CCmdUI* pCmdUI);
	afx_msg void OnUpdateViewTileGrid(CCmdUI* pCmdUI);
	afx_msg void OnUpdateViewUnderground(CCmdUI* pCmdUI);
	afx_msg void OnViewPassability();
	afx_msg void OnViewTileGrid();
	afx_msg void OnViewUnderground();
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnWindowPosChanging(WINDOWPOS* lpwndpos);
	DECLARE_MESSAGE_MAP()

private:
	friend class map_window_details::t_drop_target;
	friend class map_window_details::t_internal_map_data;

	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_map_window, 0x44)

#endif
