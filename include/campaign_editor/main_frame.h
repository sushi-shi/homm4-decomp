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

#include "campaign_doc.h"
#include "campaign_view.h"
#include "elevation_tool_options_dialog.h"
#include "eraser_tool_options_dialog.h"
#include "map_window.h"
#include "mini_map_window.h"
#include "objective_toolkit.h"
#include "owned_ptr.h"
#include "shared_ptr.h"
#include "terrain_tool_options_dialog.h"

class t_adv_object_palette_metagroup;
class t_child_frame;
class t_docking_frame;
class t_fixed_size_docking_frame;
class t_obstacle_tool_options_dialog;

class t_main_frame : public SECWorkbook,
					 public t_campaign_view_client,
					 public t_map_window_static_state_viewer,
					 public t_mini_map_window_client,
					 public t_eraser_tool_options_dialog_client,
					 public t_terrain_tool_options_dialog_client,
					 public t_road_tool_options_dialog_client,
					 public t_rock_terrain_tool_options_dialog_client,
					 public t_elevation_tool_options_dialog_client,
					 public t_campaign_doc_body_viewer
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
	virtual void on_maximum_distance_changed(t_elevation_tool_options_dialog& dialog, int distance);

	// Of t_campaign_doc_body_viewer.
	virtual void on_removing_adv_object(int map_id, int object_id);
	virtual void on_removing_multiple_adv_objects(int map_id, t_vector_set<int> const& object_ids);

protected:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	DECLARE_MESSAGE_MAP()

private:
	std::string                                      m_directory;
	int                                              m_find_start_id; // the first object that the search found, or -1
	int                                              m_unknown_244;
	std::vector<std::string>                         m_object_names; // of all types, in the order of the alphabet
	int                                              m_find_index; // of the name that is looked for
	bool                                             m_palette_is_active;
	bool                                             m_map_is_active;
	t_owned_ptr<SECToolBarManager>                   m_owned_tool_bar_manager;
	t_owned_ptr<SECMenuBar>                          m_owned_menu_bar;
	UINT*                                            m_tool_bar_ids;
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
	int                                              m_unknown_2d4;
	bool                                             m_is_minimized;
}; // SIZE(t_main_frame, 0x2dc)

#endif
