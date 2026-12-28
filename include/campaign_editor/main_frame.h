// The main window of the editor: the toolbars, the bars with the small map, the palette and the
// options of the tools, and the windows of the campaigns with a tab for each.
//
// Evidence: the name of the class and its bases are in the type information. The names of the
// members and of the file are ours; the unit stands between listbox_with_delete_handler and
// map_renderer in the link. Only what other units use is declared yet.
#ifndef MAIN_FRAME_H
#define MAIN_FRAME_H

#include <string>

#include "campaign_doc.h"
#include "campaign_view.h"
#include "elevation_tool_options_dialog.h"
#include "eraser_tool_options_dialog.h"
#include "map_window.h"
#include "mini_map_window.h"
#include "objective_toolkit.h"
#include "terrain_tool_options_dialog.h"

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
	// Whether the map that is shown has an area that the brush can fill, and fill it.
	bool can_paint_obstacles() const;
	void paint_obstacles();

	std::string const& get_directory() const // of the editor
	{
		return m_directory;
	}

private:
	std::string m_directory;
};

#endif
