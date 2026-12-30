// The main window of the editor: the toolbars, the bars with the small map, the palette and the
// options of the tools, and the windows of the campaigns with a tab for each.
//
// Evidence: the name of the class and its bases are in the type information. The names of the
// members and of the file are ours; the unit stands between listbox_with_delete_handler and
// map_renderer in the link.
#ifndef MAIN_FRAME_H
#define MAIN_FRAME_H

#include <memory>
#include <string>
#include <vector>

#include "objective_toolkit.h"

#include "campaign_doc.h"
#include "campaign_view.h"
#include "elevation_tool_options_dialog.h"
#include "eraser_tool_options_dialog.h"
#include "map_window.h"
#include "mini_map_window.h"
#include "owned_ptr.h"
#include "shared_ptr.h"
#include "terrain_tool_options_dialog.h"

class t_adv_object_palette_metagroup;
class t_child_frame;
class t_docking_frame;
class t_editor_adv_object;
class t_fixed_size_docking_frame;
class t_obstacle_tool_options_dialog;

// The files with the user's brushes for obstacles and with those that the editor comes with. They
// stand in the directory of the editor.
extern std::string const k_current_obstacle_brush_file_name;
extern std::string const k_default_obstacle_brush_file_name;

// Messages for the main window about which window has the focus. The search for an object starts
// with the one that is selected there.
UINT const k_message_map_activated = WM_APP + 1;
UINT const k_message_palette_activated = WM_APP + 2;
UINT const k_message_map_deactivated = WM_APP + 3;
UINT const k_message_palette_deactivated = WM_APP + 4;

class t_main_frame : public SECWorkbook,
					 private t_campaign_view_client,
					 private t_map_window_static_state_viewer,
					 private t_mini_map_window_client,
					 private t_eraser_tool_options_dialog_client,
					 private t_terrain_tool_options_dialog_client,
					 private t_road_tool_options_dialog_client,
					 private t_rock_terrain_tool_options_dialog_client,
					 private t_elevation_tool_options_dialog_client,
					 private t_campaign_doc_body_viewer
{
public:
	t_main_frame(UINT id, std::string const& directory); // throw( t_constructor_failure<t_main_frame> )
	virtual ~t_main_frame();

	// Whether the map that is shown has an area that the brush can fill, and fill it.
	bool can_paint_obstacles() const;
	void paint_obstacles();

	// The window for a campaign, with the menu, the icon and the title of the resource id.
	std::auto_ptr<t_child_frame> create_child_frame(UINT id, CCreateContext* context);

	t_adv_object_palette_metagroup& get_adv_object_palette_metagroup()
	{
		return *m_adv_object_palette_metagroup;
	}
	std::string const& get_directory() const // of the editor
	{
		return m_directory;
	}

	virtual BOOL    DestroyWindow();
	virtual void    GetMessageString(UINT nID, CString& rMessage) const;
	virtual BOOL    OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);
	virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);

	// Of t_campaign_view_client.
	virtual void on_mouse_at(t_campaign_view& view, t_map_point_2d const& point);
	virtual void on_mouse_left(t_campaign_view& view);
	virtual void on_view_moved(t_campaign_view& view, t_screen_point const& pos);
	virtual void on_activated(t_campaign_view& view, bool activated);
	virtual void on_destroyed(t_campaign_view& view);
	virtual void on_view_resized(t_campaign_view& view, t_screen_point const& pos, t_screen_point const& size);
	virtual void on_view_level_changed(t_campaign_view& view, int level);
	virtual void on_map_selected(t_campaign_view& view, int map_id);

	// Of t_map_window_static_state_viewer.
	virtual void on_brush_size_changed(int old_size, int new_size);
	virtual void on_elevation_brush_size_changed(int old_size, int new_size);
	virtual void on_max_elevation_distance_changed(int old_distance, int new_distance);
	virtual void on_mode_changed(t_map_window_mode old_mode, t_map_window_mode new_mode);
	virtual void on_obstacle_brush_changed();
	virtual void on_player_changed(t_player_color old_player, t_player_color new_player);
	virtual void on_road_type_changed(t_road_type old_type, t_road_type new_type);
	virtual void on_rock_terrain_type_changed(t_rock_terrain_type old_type, t_rock_terrain_type new_type);
	virtual void on_terrain_type_changed(t_terrain_type old_type, int old_subtype, t_terrain_type new_type,
	                                     int new_subtype);

	// Of t_mini_map_window_client.
	virtual void on_view_moved(t_mini_map_window& window, t_screen_point const& pos);

	// Of the dialogs with the options of the tools.
	virtual void on_brush_size_changed(t_eraser_tool_options_dialog& dialog, int size);
	virtual void on_terrain_type_changed(t_terrain_tool_options_dialog& dialog, t_terrain_type type, int subtype);
	virtual void on_brush_size_changed(t_terrain_tool_options_dialog& dialog, int size);
	virtual void on_road_type_changed(t_road_tool_options_dialog& dialog, t_road_type type);
	virtual void on_brush_size_changed(t_road_tool_options_dialog& dialog, int size);
	virtual void on_rock_terrain_type_changed(t_rock_terrain_tool_options_dialog& dialog, t_rock_terrain_type type);
	virtual void on_brush_size_changed(t_rock_terrain_tool_options_dialog& dialog, int size);
	virtual void on_brush_size_changed(t_elevation_tool_options_dialog& dialog, int size);
	virtual void on_max_distance_changed(t_elevation_tool_options_dialog& dialog, int distance);

	// Of t_campaign_doc_body_viewer.
	virtual void on_removing_adv_object(int map_id, int object_id);
	virtual void on_removing_multiple_adv_objects(int map_id, t_vector_set<int> const& object_ids);

protected:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	// t_campaign_editor_app owns this window. CFrameWnd would delete it when the handle goes away.
	virtual void PostNcDestroy();

	afx_msg int     OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void    OnDestroy();
	afx_msg void    OnSize(UINT nType, int cx, int cy);
	afx_msg void    on_add_second_level();
	afx_msg void    on_customize();
	afx_msg void    on_elevation_tool();
	afx_msg void    on_eraser();
	afx_msg void    on_find_next();
	afx_msg void    on_find_object_type_changed();
	afx_msg void    on_find_previous();
	afx_msg void    on_find_selected_type();
	afx_msg void    on_forest_mountain_tool();
	afx_msg BOOL    on_need_tooltip_text(UINT id, NMHDR* header, LRESULT* result);
	afx_msg void    on_player_blue();
	afx_msg void    on_player_box_changed();
	afx_msg void    on_player_gray();
	afx_msg void    on_player_green();
	afx_msg void    on_player_orange();
	afx_msg void    on_player_purple();
	afx_msg void    on_player_red();
	afx_msg void    on_player_teal();
	afx_msg void    on_player_tool();
	afx_msg void    on_road_tool();
	afx_msg void    on_rock_terrain_tool();
	afx_msg void    on_selection_tool();
	afx_msg void    on_terrain_tool();
	afx_msg LRESULT on_tool_bar_window_notify(WPARAM wParam, LPARAM lParam);
	afx_msg void    on_view_animation();
	afx_msg void    on_view_mini_map();
	afx_msg void    on_view_object_palettes();
	afx_msg void    on_view_tool_options();
	afx_msg void    on_update_add_second_level(CCmdUI* pCmdUI);
	afx_msg void    on_update_elevation_tool(CCmdUI* pCmdUI);
	afx_msg void    on_update_eraser(CCmdUI* pCmdUI);
	afx_msg void    on_update_forest_mountain_tool(CCmdUI* pCmdUI);
	afx_msg void    on_update_player_blue(CCmdUI* pCmdUI);
	afx_msg void    on_update_player_gray(CCmdUI* pCmdUI);
	afx_msg void    on_update_player_green(CCmdUI* pCmdUI);
	afx_msg void    on_update_player_orange(CCmdUI* pCmdUI);
	afx_msg void    on_update_player_purple(CCmdUI* pCmdUI);
	afx_msg void    on_update_player_red(CCmdUI* pCmdUI);
	afx_msg void    on_update_player_teal(CCmdUI* pCmdUI);
	afx_msg void    on_update_road_tool(CCmdUI* pCmdUI);
	afx_msg void    on_update_rock_terrain_tool(CCmdUI* pCmdUI);
	afx_msg void    on_update_selection_tool(CCmdUI* pCmdUI);
	afx_msg void    on_update_terrain_tool(CCmdUI* pCmdUI);
	afx_msg void    on_update_view_animation(CCmdUI* pCmdUI);
	afx_msg void    on_update_view_mini_map(CCmdUI* pCmdUI);
	afx_msg void    on_update_view_object_palettes(CCmdUI* pCmdUI);
	afx_msg void    on_update_view_tool_options(CCmdUI* pCmdUI);
	DECLARE_MESSAGE_MAP()

private:
	// What the search for the type of an object says.
	enum t_type_search_result
	{
		k_type_is_selected, // already
		k_type_found,
		k_type_not_found
	};

	void                 clear_map();
	void                 create_adv_object_palettes();
	void                 create_tool_options();
	void                 fill_object_names();
	HWND                 get_sending_window();
	void                 find_next(bool select);
	void                 find_previous(bool select);
	t_shared_ptr<CWnd>   get_tool_options(t_map_window_mode mode) const; // null for a tool without
	// Whether the object has the type that is looked for. Then the next search starts from it, and
	// `select` shows it on the map.
	bool                 match_object(int const& object_id, bool select);
	void                 load_layout();
	void                 load_obstacle_brushes();
	void                 remove_second_expansion_buttons();
	void                 reset_adv_object_palettes();
	void                 save_layout();
	void                 set_find_index(int index);
	t_type_search_result set_find_type(std::string const& name);
	t_type_search_result set_find_type(t_editor_adv_object const& object);
	void                 set_pane_sizes();
	void                 show_map(t_campaign_view& view, int map_id);

	std::string                                      m_directory;
	int                                              m_find_start_id; // the first object that the search found, or -1
	int                                              m_unknown_244; // Dead in retail (never used): nothing touches it
	std::vector<std::string>                         m_object_names; // of all types, in the order of the alphabet
	int                                              m_find_index; // the name of the type that is looked for
	bool                                             m_palette_is_active;
	bool                                             m_map_is_active;
	t_owned_ptr<SECToolBarManager>                   m_owned_tool_bar_manager;
	t_owned_ptr<SECMenuBar>                          m_owned_menu_bar;
	t_owned_array<UINT>                              m_tool_bar_ids; // the commands of the toolbar
	UINT                                             m_num_tool_bar_ids;
	t_owned_ptr<SECStatusBar>                        m_status_bar;
	t_owned_ptr<t_mini_map_window>                   m_mini_map_window;
	t_owned_ptr<t_adv_object_palette_metagroup>      m_adv_object_palette_metagroup;
	t_owned_ptr<t_docking_frame>                     m_adv_object_palette_frame;
	t_campaign_view*                                 m_view; // the active one, or null
	t_shared_ptr<t_eraser_tool_options_dialog>       m_eraser_tool_options;
	t_shared_ptr<t_terrain_tool_options_dialog>      m_terrain_tool_options;
	t_shared_ptr<t_road_tool_options_dialog>         m_road_tool_options;
	t_shared_ptr<t_rock_terrain_tool_options_dialog> m_rock_terrain_tool_options;
	t_shared_ptr<t_elevation_tool_options_dialog>    m_elevation_tool_options;
	t_shared_ptr<t_obstacle_tool_options_dialog>     m_obstacle_tool_options;
	t_owned_ptr<t_fixed_size_docking_frame>          m_tool_options_frame;
	bool                                             m_shows_tool_options;
	t_campaign_view*                                 m_mouse_view; // the one with the mouse, or null
	bool                                             m_is_minimized;
}; // SIZE(t_main_frame, 0x2dc)

#endif
