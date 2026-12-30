// The main window of the editor.
//
// Evidence: the names of the functions are ours, but for those that stand for one of MFC.
//
// Evidence: the two bad_cast constructors in this object, at 0x005d05f0 and 0x005d17d0, belong
// to the global class. Only <typeinfo.h> has it. It shares its guard with <typeinfo>, which
// <string> reads, so the first of the two counts and <typeinfo.h> was read before stdafx.h. No
// other unit has the class. Which header brought it is not known: one of the toolkit's, which we
// lack, would be the likely one.
#include <typeinfo.h>

#include "stdafx.h"
#include "main_frame.h"

#include <bitset>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <string.h>

#include "adv_object_palette_metagroup.h"
#include "adv_object_palette_metagroup_page.h"
#include "adv_object_palette_metagroup_window.h"
#include "adv_object_strings.h"
#include "adv_object_type_properties.h"
#include "campaign_editor.h"
#include "campaign_editor_strings.h"
#include "child_frame.h"
#include "compressed_filter.h"
#include "constructor_failure.h"
#include "directory_changer.h"
#include "dock_bar.h"
#include "docking_frame.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "editor_campaign.h"
#include "editor_player_name.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "expansion_version.h"
#include "external_string.h"
#include "fixed_size_docking_frame.h"
#include "format_string.h"
#include "handler.h"
#include "installed_expansion.h"
#include "map_level.h"
#include "mfc_control_item_insert_failure.h"
#include "mfc_dc_state.h"
#include "minimization_noticer.h"
#include "obstacle_brush_customize_page.h"
#include "obstacle_paint_brush_list.h"
#include "obstacle_tool_options_dialog.h"
#include "resource.h"
#include "streambuf_operators.h"
#include "temporary_file.h"
#include "terrain_subtype.h"
#include "tile_size.h"

std::string const k_current_obstacle_brush_file_name = "current.pbg";
std::string const k_default_obstacle_brush_file_name = "default.pbg";

// The toolbar has created one of its boxes, or something has happened to it.
static UINT const k_tool_bar_window_notify = RegisterWindowMessage("WM_SECTOOLBARWNDNOTIFY");

namespace
{

UINT const k_mini_map_id = 0xe805;
UINT const k_tool_options_id = 0xe806;
UINT const k_adv_object_palettes_id = 0xe807;

UINT const k_status_bar_indicators[] = {ID_SEPARATOR, ID_SEPARATOR, ID_SEPARATOR, ID_SEPARATOR};

// The panes behind the one for the messages: where the mouse stands, and the level that is shown.
int const k_row_pane = 1;
int const k_column_pane = 2;
int const k_level_pane = 3;

UINT const k_second_expansion_commands[] = {ID_TOOLS_FOREST_MOUNTAIN_TOOL, ID_EDIT_FIND_PREVIOUS,
                                            ID_EDIT_FIND_OBJECT_TYPE, ID_EDIT_FIND_NEXT};

// The section of the registry with the places of the windows, and its entries.
char const k_layout_key[] = "layout";
char const k_window_placement_key[] = "window_placement";
char const k_last_layout_version_key[] = "last_layout_version";
char const k_bar_state_key[] = "bar_state";

// The buttons of the toolbar that are boxes.
BEGIN_BUTTON_MAP(k_button_infos)
	COMBO_BUTTON(ID_TOOLS_PLAYER, IDC_CHOICE_PLAYER, SEC_TBBS_VCENTER, CBS_DROPDOWNLIST | WS_VSCROLL, 150, 40, 450)
	COMBO_BUTTON(ID_EDIT_FIND_OBJECT_TYPE, IDC_FIND_OBJECT_TYPE, SEC_TBBS_VCENTER, CBS_DROPDOWNLIST | WS_VSCROLL, 150, 40, 450)
END_BUTTON_MAP()

VA(0x005cb260, 0x221)
std::auto_ptr<t_adv_object_palette_metagroup> load_adv_object_palettes(std::string const& directory)
{
	std::auto_ptr<t_adv_object_palette_metagroup> result(new t_adv_object_palette_metagroup);

	try
	{
		t_directory_changer directory_changer(directory.c_str());
		std::filebuf        file;

		if (file.open("current.aop", std::ios::in | std::ios::binary) != NULL
		    || file.open("default.aop", std::ios::in | std::ios::binary) != NULL)
			result->read(file);
	}
	catch (t_constructor_failure<t_directory_changer> const&)
	{
	}
	return result;
}

} // namespace

BEGIN_MESSAGE_MAP(t_main_frame, SECWorkbook)
	ON_WM_CREATE()
	ON_WM_DESTROY()
	ON_WM_SIZE()
	ON_COMMAND(ID_EDIT_FIND_NEXT, on_find_next)
	ON_CBN_SELCHANGE(IDC_FIND_OBJECT_TYPE, on_find_object_type_changed)
	ON_COMMAND(ID_EDIT_FIND_PREVIOUS, on_find_previous)
	ON_COMMAND(ID_EDIT_FIND_SELECTED_TYPE, on_find_selected_type)
	ON_COMMAND(ID_PLAYER_RED, on_player_red)
	ON_COMMAND(ID_PLAYER_BLUE, on_player_blue)
	ON_COMMAND(ID_PLAYER_GREEN, on_player_green)
	ON_COMMAND(ID_PLAYER_ORANGE, on_player_orange)
	ON_COMMAND(ID_PLAYER_PURPLE, on_player_purple)
	ON_COMMAND(ID_PLAYER_TEAL, on_player_teal)
	ON_COMMAND(ID_PLAYER_GRAY, on_player_gray)
	ON_COMMAND(ID_TOOLS_PLAYER, on_player_tool)
	ON_CBN_SELCHANGE(IDC_CHOICE_PLAYER, on_player_box_changed)
	ON_NOTIFY_EX_RANGE(TTN_NEEDTEXT, 0, 0xffff, on_need_tooltip_text)
	ON_REGISTERED_MESSAGE(k_tool_bar_window_notify, on_tool_bar_window_notify)
	ON_COMMAND(ID_VIEW_CUSTOMIZE, on_customize)
	ON_COMMAND(ID_TOOLS_ELEVATION_TOOL, on_elevation_tool)
	ON_COMMAND(ID_TOOLS_ERASER, on_eraser)
	ON_COMMAND(ID_TOOLS_ROAD_TOOL, on_road_tool)
	ON_COMMAND(ID_TOOLS_ROCK_TERRAIN_TOOL, on_rock_terrain_tool)
	ON_COMMAND(ID_TOOLS_SELECTION_TOOL, on_selection_tool)
	ON_COMMAND(ID_TOOLS_TERRAIN_TOOL, on_terrain_tool)
	ON_COMMAND(ID_CAMPAIGN_ADD_SECOND_LEVEL, on_add_second_level)
	ON_UPDATE_COMMAND_UI(ID_PLAYER_RED, on_update_player_red)
	ON_UPDATE_COMMAND_UI(ID_PLAYER_BLUE, on_update_player_blue)
	ON_UPDATE_COMMAND_UI(ID_PLAYER_GREEN, on_update_player_green)
	ON_UPDATE_COMMAND_UI(ID_PLAYER_ORANGE, on_update_player_orange)
	ON_UPDATE_COMMAND_UI(ID_PLAYER_PURPLE, on_update_player_purple)
	ON_UPDATE_COMMAND_UI(ID_PLAYER_TEAL, on_update_player_teal)
	ON_UPDATE_COMMAND_UI(ID_PLAYER_GRAY, on_update_player_gray)
	ON_UPDATE_COMMAND_UI(ID_TOOLS_ELEVATION_TOOL, on_update_elevation_tool)
	ON_UPDATE_COMMAND_UI(ID_TOOLS_ERASER, on_update_eraser)
	ON_UPDATE_COMMAND_UI(ID_TOOLS_ROAD_TOOL, on_update_road_tool)
	ON_UPDATE_COMMAND_UI(ID_TOOLS_ROCK_TERRAIN_TOOL, on_update_rock_terrain_tool)
	ON_UPDATE_COMMAND_UI(ID_TOOLS_SELECTION_TOOL, on_update_selection_tool)
	ON_UPDATE_COMMAND_UI(ID_TOOLS_TERRAIN_TOOL, on_update_terrain_tool)
	ON_UPDATE_COMMAND_UI(ID_CAMPAIGN_ADD_SECOND_LEVEL, on_update_add_second_level)
	ON_UPDATE_COMMAND_UI(ID_VIEW_ANIMATION, on_update_view_animation)
	ON_UPDATE_COMMAND_UI(ID_VIEW_MINI_MAP, on_update_view_mini_map)
	ON_UPDATE_COMMAND_UI(ID_VIEW_OBJECT_PALETTES, on_update_view_object_palettes)
	ON_UPDATE_COMMAND_UI(ID_VIEW_TOOL_OPTIONS, on_update_view_tool_options)
	ON_COMMAND(ID_VIEW_ANIMATION, on_view_animation)
	ON_COMMAND(ID_VIEW_MINI_MAP, on_view_mini_map)
	ON_COMMAND(ID_VIEW_OBJECT_PALETTES, on_view_object_palettes)
	ON_COMMAND(ID_VIEW_TOOL_OPTIONS, on_view_tool_options)
	ON_COMMAND(ID_TOOLS_FOREST_MOUNTAIN_TOOL, on_forest_mountain_tool)
	ON_UPDATE_COMMAND_UI(ID_TOOLS_FOREST_MOUNTAIN_TOOL, on_update_forest_mountain_tool)
END_MESSAGE_MAP()

VA(0x005cb610, 0x3fc)
t_main_frame::t_main_frame(UINT id, std::string const& directory)
	: m_directory(directory), m_find_index(0), m_palette_is_active(false), m_map_is_active(false),
	  m_num_tool_bar_ids(0), m_view(NULL), m_shows_tool_options(true), m_mouse_view(NULL), m_is_minimized(false)
{
	fill_object_names();
	m_owned_tool_bar_manager.reset(new SECToolBarManager(this));
	m_pControlBarManager = m_owned_tool_bar_manager.get();
	m_owned_menu_bar.reset(new SECMDIMenuBar);
	m_pMenuBar = m_owned_menu_bar.get();
	EnableBmpMenus();
	if (!LoadFrame(id))
		throw t_constructor_failure<t_main_frame>("");
	t_map_window::add_static_state_viewer(this);
}

VA(0x005cbc10, 0x39d)
t_main_frame::~t_main_frame()
{
	t_map_window::remove_static_state_viewer(this);
}

VA(0x005cbfb0, 0x33d)
void t_main_frame::fill_object_names()
{
	std::set<std::string> names;

	for (t_adv_object_type type = t_adv_object_type(0); type < k_adv_object_type_count; enum_incr(type))
	{
		t_adv_object_type_properties const& properties = get_adv_object_type_properties(type);

		if (!properties.has_subtypes())
		{
			t_qualified_adv_object_type qualified_type(type);

			names.insert(get_name(qualified_type));
		}
		else
			for (int major_subtype = 0; properties.get_subtype_count() > major_subtype; major_subtype++)
			{
				t_adv_object_major_subtype_properties const& subtype_properties =
				    properties.get_subtype_properties(major_subtype);

				if (!subtype_properties.has_subtypes())
				{
					t_qualified_adv_object_type qualified_type(type, major_subtype);

					names.insert(get_name(qualified_type));
				}
				else
					for (int minor_subtype = 0; subtype_properties.get_subtype_count() > minor_subtype; minor_subtype++)
					{
						t_qualified_adv_object_type qualified_type(type, major_subtype, minor_subtype);

						names.insert(get_name(qualified_type));
					}
			}
	}
	names.erase("");
	m_object_names.clear();
	m_object_names.reserve(names.size());
	for (std::set<std::string>::const_iterator name = names.begin(); name != names.end(); name++)
		m_object_names.push_back(*name);
}

VA(0x005cc3f0, 0x8c)
std::auto_ptr<t_child_frame> t_main_frame::create_child_frame(UINT id, CCreateContext* context)
{
	return std::auto_ptr<t_child_frame>(new t_child_frame(this, id, context, *this, m_is_minimized));
}

// The next one of the bars that is a toolbar, or null.
inline SECCustomToolBar* get_next_tool_bar(CPtrList const& bars, POSITION& position)
{
	while (position != NULL)
	{
		SECCustomToolBar* result =
		    dynamic_cast<SECCustomToolBar*>(static_cast<CControlBar*>(bars.GetNext(position)));

		if (result != NULL)
			return result;
	}
	return NULL;
}

// The commands that need the second expansion have no button without it.
inline void t_main_frame::remove_second_expansion_buttons()
{
	POSITION          position = m_listControlBars.GetHeadPosition();
	SECCustomToolBar* bar;

	while ((bar = get_next_tool_bar(m_listControlBars, position)) != NULL)
	{
		for (int i = 0; i < ELEMENTS_OF(k_second_expansion_commands); i++)
		{
			int index;

			while ((index = bar->CommandToIndex(k_second_expansion_commands[i])) >= 0)
				bar->RemoveButton(index);
		}
	}
}

void t_main_frame::PostNcDestroy()
{
}

VA(0x005cc480, 0x3b0)
int t_main_frame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (SECWorkbook::OnCreate(lpCreateStruct) == -1)
		return -1;

	try
	{
		m_is_minimized = IsIconic() != 0;
		m_owned_tool_bar_manager->SetButtonMap(k_button_infos);
		if (!m_owned_tool_bar_manager->LoadToolBarResource(IDR_MAINFRAME, IDR_MAINFRAME))
			return -1;

		UINT* ids;

		m_owned_tool_bar_manager->DefineDefaultToolBar(AFX_IDW_TOOLBAR, CString(k_standard_toolbar_str.c_str()),
		                                               IDR_MAINFRAME, m_num_tool_bar_ids, ids);
		if (get_installed_expansion() < k_winds_of_war)
		{
			UINT i = 0;

			while (i < m_num_tool_bar_ids)
			{
				UINT id = ids[i];
				bool is_removed = false;

				for (int j = 0; !is_removed && j < ELEMENTS_OF(k_second_expansion_commands); j++)
					if (id == k_second_expansion_commands[j])
					{
						if (i + 1 < m_num_tool_bar_ids)
							memmove(&ids[i], &ids[i + 1], (m_num_tool_bar_ids - (i + 1)) * sizeof(UINT));
						m_num_tool_bar_ids--;
						is_removed = true;
					}
				if (!is_removed)
					i++;
			}
		}
		m_tool_bar_ids.reset(ids);
		m_owned_tool_bar_manager->EnableCoolLook();
		m_status_bar.reset(new SECStatusBar);
		if (!m_status_bar->Create(this))
			return -1;
		if (!m_status_bar->SetIndicators(k_status_bar_indicators, ELEMENTS_OF(k_status_bar_indicators)))
			return -1;
		m_pFloatingFrameClass = RUNTIME_CLASS(t_mini_dock_frame_window);
		m_pDockBarClass = RUNTIME_CLASS(t_dock_bar);
		EnableDocking(CBRS_ALIGN_ANY);
		m_owned_tool_bar_manager->SetMenuInfo(2, IDR_MAINFRAME, IDR_CAMPAIGN);
		m_owned_tool_bar_manager->SetDefaultDockState();
		m_find_start_id = k_no_object;
		load_obstacle_brushes();
		m_mini_map_window.reset(new t_mini_map_window(this, k_mini_map_id, *this));
		m_mini_map_window->EnableDocking(CBRS_ALIGN_ANY);
		DockControlBarEx(m_mini_map_window.get(), AFX_IDW_DOCKBAR_LEFT);
		create_tool_options();
		create_adv_object_palettes();
		set_pane_sizes();
		SetWorkbookMode();
		load_layout();
		if (get_installed_expansion() < k_winds_of_war)
			remove_second_expansion_buttons();
	}
	catch (...)
	{
		DestroyWindow();
		throw;
	}
	return 0;
}

VA(0x005cc830, 0x53)
void t_main_frame::OnSize(UINT nType, int cx, int cy)
{
	SECWorkbook::OnSize(nType, cx, cy);
	if (nType == SIZE_MINIMIZED)
	{
		if (!m_is_minimized)
		{
			m_is_minimized = true;
			notify_of_minimization(*this);
		}
	}
	else if (m_is_minimized)
	{
		m_is_minimized = false;
		notify_of_restoration(*this);
	}
}

VA(0x005cc890, 0x178)
void t_main_frame::create_adv_object_palettes()
{
	m_adv_object_palette_metagroup = load_adv_object_palettes(m_directory);

	std::auto_ptr<CWnd> window(new t_adv_object_palette_metagroup_window(this, *m_adv_object_palette_metagroup));

	m_adv_object_palette_frame.reset(new t_docking_frame(this, NULL, k_adv_object_palettes_id));
	window->SetParent(m_adv_object_palette_frame.get());
	m_adv_object_palette_frame->set_client(window);
	m_adv_object_palette_frame->EnableDocking(CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT);
	DockControlBarEx(m_adv_object_palette_frame.get(), AFX_IDW_DOCKBAR_RIGHT, 0, 0, 1.0f, 245);
}

VA(0x005cca10, 0x274)
void t_main_frame::load_obstacle_brushes()
{
	if (get_installed_expansion() >= k_winds_of_war)
	{
		try
		{
			t_directory_changer directory_changer(m_directory.c_str());
			std::filebuf        file;

			if (file.open(k_current_obstacle_brush_file_name.c_str(), std::ios::in | std::ios::binary) != NULL
			    || file.open(k_default_obstacle_brush_file_name.c_str(), std::ios::in | std::ios::binary) != NULL)
			{
				t_inflate_filter             stream(file);
				t_adv_object_type_change_set accepted_changes;

				if (!g_obstacle_paint_brushes.read(stream, k_adv_object_source_brush, accepted_changes))
					throw t_streambuf_read_failure();
			}
		}
		catch (std::exception const&)
		{
		}
	}
	t_map_window::set_obstacle_brush(g_obstacle_paint_brushes.size() == 0 ? NULL : &g_obstacle_paint_brushes.front());
}

namespace
{

inline CSize get_larger_size(CSize const& left, CSize const& right)
{
	return CSize(__max(left.cx, right.cx), __max(left.cy, right.cy));
}

} // namespace

// The tools that have a dialog with options.
inline std::bitset<k_map_window_mode_count> const& get_modes_with_options()
{
	static std::bitset<k_map_window_mode_count> result;
	static bool                                 is_filled = false;

	if (!is_filled)
	{
		result.set(k_map_window_erase);
		result.set(k_map_window_terrain);
		result.set(k_map_window_road);
		result.set(k_map_window_rock_terrain);
		result.set(k_map_window_elevation);
		result.set(k_map_window_obstacles);
		is_filled = true;
	}
	return result;
}

VA(0x005ccc90, 0x79f)
void t_main_frame::create_tool_options()
{
	t_map_window::set_terrain_type(k_terrain_grass, k_grass_dry);
	t_map_window::set_road_type(k_road_none);
	t_map_window::set_rock_terrain_type(k_rock_none);
	t_map_window::set_brush_size(1);
	t_map_window::set_elevation_brush_size(1);
	t_map_window::set_max_elevation_distance(1);
	m_eraser_tool_options = new t_eraser_tool_options_dialog(this, *this, 1);
	m_terrain_tool_options = new t_terrain_tool_options_dialog(this, *this, k_terrain_grass, k_grass_dry, 1);
	m_road_tool_options = new t_road_tool_options_dialog(this, *this, k_road_none, 1);
	m_rock_terrain_tool_options = new t_rock_terrain_tool_options_dialog(this, *this, k_rock_none, 1);
	m_elevation_tool_options = new t_elevation_tool_options_dialog(this, *this, 1, 1);
	m_obstacle_tool_options = new t_obstacle_tool_options_dialog(this);

	CSize size = m_eraser_tool_options->get_size();

	size = get_larger_size(size, m_terrain_tool_options->get_size());
	size = get_larger_size(size, m_road_tool_options->get_size());
	size = get_larger_size(size, m_rock_terrain_tool_options->get_size());
	size = get_larger_size(size, m_elevation_tool_options->get_size());
	size = get_larger_size(size, m_obstacle_tool_options->get_size());
	m_tool_options_frame.reset(
	    new t_fixed_size_docking_frame(this, k_tool_options_caption_str.c_str(), k_tool_options_id, size));
	m_eraser_tool_options->SetParent(m_tool_options_frame.get());
	m_terrain_tool_options->SetParent(m_tool_options_frame.get());
	m_road_tool_options->SetParent(m_tool_options_frame.get());
	m_rock_terrain_tool_options->SetParent(m_tool_options_frame.get());
	m_elevation_tool_options->SetParent(m_tool_options_frame.get());
	m_obstacle_tool_options->SetParent(m_tool_options_frame.get());

	static std::bitset<k_map_window_mode_count> const& modes_with_options = get_modes_with_options();
	t_map_window_mode                                  mode = t_map_window::get_mode();

	if (m_shows_tool_options && modes_with_options[mode])
	{
		t_shared_ptr<CWnd> dialog = get_tool_options(mode);

		m_tool_options_frame->set_client(dialog);
		dialog->ShowWindow(SW_SHOW);
	}
	else
		m_tool_options_frame->ShowWindow(SW_HIDE);
	m_tool_options_frame->EnableDocking(CBRS_ALIGN_ANY);
	DockControlBarEx(m_tool_options_frame.get(), AFX_IDW_DOCKBAR_LEFT, 1);
}

// Makes the type of that name the one that is looked for.
inline t_main_frame::t_type_search_result t_main_frame::set_find_type(std::string const& name)
{
	if (name == m_object_names[m_find_index])
		return k_type_is_selected;

	int i;

	for (i = 0; m_object_names.size() > i; i++)
		if (name == m_object_names[i])
			break;
	if (m_object_names.size() != i)
	{
		set_find_index(i);
		return k_type_found;
	}
	return k_type_not_found;
}

VA(0x005cd430, 0x124)
t_main_frame::t_type_search_result t_main_frame::set_find_type(t_editor_adv_object const& object)
{
	return set_find_type(object.get_name());
}

VA(0x005cd560, 0x14e)
bool t_main_frame::match_object(int const& object_id, bool select)
{
	t_editor_adventure_map const& adventure_map =
	    m_view->get_document()->get_campaign().get_map(m_view->get_map_id());

	t_editor_adv_object const& object = adventure_map.get_editor_object(object_id);

	if (object.get_name() == m_object_names[m_find_index])
	{
		if (select)
		{
			m_view->select_object(object_id);
			m_view->get_map_window()->center_on_object(object_id);
		}
		m_find_start_id = object_id;
		return true;
	}
	return false;
}

VA(0x005cd6b0, 0x128)
t_shared_ptr<CWnd> t_main_frame::get_tool_options(t_map_window_mode mode) const
{
	t_shared_ptr<CWnd> result;

	switch (mode)
	{
	case k_map_window_erase:
		result = m_eraser_tool_options;
		break;
	case k_map_window_terrain:
		result = m_terrain_tool_options;
		break;
	case k_map_window_road:
		result = m_road_tool_options;
		break;
	case k_map_window_rock_terrain:
		result = m_rock_terrain_tool_options;
		break;
	case k_map_window_elevation:
		result = m_elevation_tool_options;
		break;
	case k_map_window_obstacles:
		result = m_obstacle_tool_options;
		break;
	default:
		break;
	}
	return result;
}

namespace
{

// Chosen, not proven: that this is a function, like the one for the width of a text.
//
// Evidence: VC6 loads tmAveCharWidth at 0x005cd896, behind GetTextExtent, which it does only when
// the TEXTMETRIC is gone by then. A TEXTMETRIC in set_pane_sizes itself is read before that call.
inline int get_average_char_width(CDC& dc)
{
	TEXTMETRIC metrics;

	dc.GetTextMetrics(&metrics);
	return metrics.tmAveCharWidth;
}

inline int get_text_width(CDC& dc, std::string const& text)
{
	return dc.GetTextExtent(text.c_str(), text.length()).cx;
}

} // namespace

VA(0x005cd7e0, 0x242)
void t_main_frame::set_pane_sizes()
{
	CClientDC             dc(m_status_bar.get());
	t_dc_selection<CFont> font(dc, m_status_bar->GetFont());
	int                   char_width = get_average_char_width(dc);

	m_status_bar->SetPaneInfo(k_row_pane, ID_SEPARATOR, SBPS_NORMAL,
	                          get_text_width(dc, k_row_coordinate_label_str) + char_width * 5);
	m_status_bar->SetPaneText(k_row_pane, k_row_coordinate_label_str.c_str());
	m_status_bar->SetPaneInfo(k_column_pane, ID_SEPARATOR, SBPS_NORMAL,
	                          get_text_width(dc, k_column_coordinate_label_str) + char_width * 5);
	m_status_bar->SetPaneText(k_column_pane, k_column_coordinate_label_str.c_str());
	m_status_bar->SetPaneInfo(k_level_pane, ID_SEPARATOR, SBPS_NORMAL,
	                          get_text_width(dc, k_level_coordinate_label_str) + char_width * 3);
	m_status_bar->SetPaneText(k_level_pane, k_level_coordinate_label_str.c_str());
}

VA(0x005cda70, 0x27)
BOOL t_main_frame::PreCreateWindow(CREATESTRUCT& cs)
{
	if (!SECWorkbook::PreCreateWindow(cs))
		return FALSE;
	cs.style &= ~WS_VISIBLE;
	return TRUE;
}

VA(0x005cdaa0, 0x2c3)
void t_main_frame::on_customize()
{
	SECToolBarSheet sheet;
	SECToolBarsPage tool_bars_page;

	tool_bars_page.SetManager(m_owned_tool_bar_manager.get());
	sheet.AddPage(&tool_bars_page);

	SECToolBarCmdPage commands_page(IDD_TOOLBAR_CUSTOMIZE, IDS_COMMAND);

	commands_page.SetManager(m_owned_tool_bar_manager.get());
	commands_page.DefineBtnGroup(k_standard_button_group_name_str.c_str(), m_num_tool_bar_ids, m_tool_bar_ids.get());
	commands_page.DefineMenuGroup(k_menu_group_name_str.c_str());
	sheet.AddPage(&commands_page);

	t_adv_object_palette_metagroup_page palettes_page(
	    *m_adv_object_palette_metagroup, bound_handler(*this, &t_main_frame::reset_adv_object_palettes));

	sheet.AddPage(&palettes_page);

	t_obstacle_brush_customize_page brushes_page;

	if (get_installed_expansion() >= k_winds_of_war)
		sheet.AddPage(&brushes_page);
	if (sheet.DoModal() == IDOK)
	{
		if (brushes_page.is_modified())
			m_obstacle_tool_options->refresh_brushes();
		if (get_installed_expansion() < k_winds_of_war)
			remove_second_expansion_buttons();
	}
}

VA(0x005cdda0, 0x32b)
BOOL t_main_frame::DestroyWindow()
{
	if (m_adv_object_palette_metagroup.get() != NULL)
	{
		std::string      file_name = make_temporary_file(m_directory);
		t_temporary_file temporary_file(file_name);
		std::filebuf     file;

		if (file.open(file_name.c_str(), std::ios::out | std::ios::binary) != NULL
		    && m_adv_object_palette_metagroup->write(file) && file.close() != NULL)
		{
			std::string     target_name = m_directory;
			WIN32_FIND_DATA find_data;

			target_name += "current.aop";

			HANDLE old_file = FindFirstFile(target_name.c_str(), &find_data);

			if (old_file != INVALID_HANDLE_VALUE)
			{
				FindClose(old_file);
				DeleteFile(target_name.c_str());
			}
			if (MoveFile(file_name.c_str(), target_name.c_str()))
				temporary_file.set_moved();
		}
	}
	save_layout();
	return SECWorkbook::DestroyWindow();
}

VA(0x005ce130, 0x55)
bool t_main_frame::can_paint_obstacles() const
{
	if (m_view == NULL)
		return false;

	t_editor_adventure_map const& adventure_map =
	    m_view->get_document()->get_campaign().get_map(m_view->get_map_id());

	return adventure_map.has_obstacle_area() || adventure_map.has_previous_obstacle_area();
}

VA(0x005ce190, 0x17c)
void t_main_frame::save_layout()
{
	WINDOWPLACEMENT placement;

	placement.length = sizeof(placement);
	if (GetWindowPlacement(&placement))
		AfxGetApp()->WriteProfileBinary(k_layout_key, k_window_placement_key, reinterpret_cast<BYTE*>(&placement),
		                                sizeof(placement));
	g_app.WriteProfileInt(k_layout_key, k_last_layout_version_key, get_installed_expansion());

	static std::bitset<k_map_window_mode_count> const& modes_with_options = get_modes_with_options();
	bool                                               is_shown = false;

	// The bar is hidden only because the tool has no options.
	if (!modes_with_options[t_map_window::get_mode()] && m_shows_tool_options)
	{
		is_shown = true;
		ShowControlBar(m_tool_options_frame.get(), TRUE, FALSE);
	}
	SaveBarState(k_bar_state_key);
	if (is_shown)
		ShowControlBar(m_tool_options_frame.get(), FALSE, FALSE);
}

VA(0x005ce310, 0xca)
void t_main_frame::load_layout()
{
	CWinApp* app = AfxGetApp();
	BYTE*    data;
	UINT     size;

	if (app->GetProfileBinary(k_layout_key, k_window_placement_key, &data, &size))
	{
		t_owned_array<BYTE> owned_data(data);
		WINDOWPLACEMENT*    placement = reinterpret_cast<WINDOWPLACEMENT*>(data);

		if (app->m_nCmdShow == SW_SHOWNORMAL)
			app->m_nCmdShow = placement->showCmd;
		placement->showCmd = SW_HIDE;
		SetWindowPlacement(placement);
	}

	UINT last_layout_version = g_app.GetProfileInt(k_layout_key, k_last_layout_version_key, 0);

	if (last_layout_version >= k_winds_of_war || get_installed_expansion() < k_winds_of_war)
		LoadBarState(k_bar_state_key);
}

VA(0x005ce3e0, 0x1e)
void t_main_frame::GetMessageString(UINT nID, CString& rMessage) const
{
	if (nID == IDC_CHOICE_PLAYER)
		nID = ID_TOOLS_PLAYER;
	SECWorkbook::GetMessageString(nID, rMessage);
}

VA(0x005ce400, 0x160)
void t_main_frame::find_next(bool select)
{
	if (get_installed_expansion() < k_winds_of_war || m_view == NULL)
		return;

	t_editor_adventure_map const& adventure_map =
	    m_view->get_document()->get_campaign().get_map(m_view->get_map_id());

	if (adventure_map.get_first_object_id() == k_no_object)
		return;

	bool found = false;

	if (m_find_start_id == k_no_object)
	{
		m_find_start_id = adventure_map.get_first_object_id();
		found = match_object(m_find_start_id, select);
	}
	if (!found && adventure_map.get_last_object_id() != m_find_start_id)
	{
		int object_id = adventure_map.get_next_object_id(m_find_start_id);

		while (adventure_map.get_last_object_id() != object_id)
		{
			found = match_object(object_id, select);
			if (found)
				break;
			object_id = adventure_map.get_next_object_id(object_id);
		}
		if (!found)
			found = match_object(object_id, select);
	}
	if (!found)
	{
		int object_id = adventure_map.get_first_object_id();

		while (object_id != m_find_start_id)
		{
			found = match_object(object_id, select);
			if (found)
				break;
			object_id = adventure_map.get_next_object_id(object_id);
		}
		if (!found && !match_object(m_find_start_id, select))
			m_find_start_id = k_no_object;
	}
}

VA(0x005ce560, 0x8)
void t_main_frame::on_find_next()
{
	find_next(true);
}

VA(0x005ce570, 0xbc)
void t_main_frame::set_find_index(int index)
{
	if (get_installed_expansion() < k_winds_of_war)
		return;

	POSITION          position = m_listControlBars.GetHeadPosition();
	SECCustomToolBar* bar;

	while ((bar = get_next_tool_bar(m_listControlBars, position)) != NULL)
	{
		int count = bar->GetBtnCount();

		for (int i = 0; i < count; i++)
		{
			SECStdBtn* button = bar->m_btns[i];

			if (button->m_nID == ID_EDIT_FIND_OBJECT_TYPE)
			{
				SECComboBtn* box = dynamic_cast<SECComboBtn*>(button);

				if (box != NULL)
					select_item(*box, index);
			}
		}
	}
	m_find_index = index;
	m_find_start_id = k_no_object;
	find_next(true);
}

VA(0x005ce630, 0x162)
void t_main_frame::find_previous(bool select)
{
	if (get_installed_expansion() < k_winds_of_war || m_view == NULL)
		return;

	t_editor_adventure_map const& adventure_map =
	    m_view->get_document()->get_campaign().get_map(m_view->get_map_id());
	bool                          found = false;

	if (adventure_map.get_first_object_id() == k_no_object)
		return;
	if (m_find_start_id == k_no_object)
	{
		m_find_start_id = adventure_map.get_last_object_id();
		found = match_object(m_find_start_id, select);
	}
	if (adventure_map.get_first_object_id() != m_find_start_id)
	{
		int object_id = adventure_map.get_prev_object_id(m_find_start_id);

		while (adventure_map.get_first_object_id() != object_id)
		{
			found = match_object(object_id, select);
			if (found)
				break;
			object_id = adventure_map.get_prev_object_id(object_id);
		}
		if (!found)
			found = match_object(object_id, select);
	}
	if (!found)
	{
		int object_id = adventure_map.get_last_object_id();

		while (object_id != m_find_start_id)
		{
			found = match_object(object_id, select);
			if (found)
				break;
			object_id = adventure_map.get_prev_object_id(object_id);
		}
		if (!found && !match_object(m_find_start_id, select))
			m_find_start_id = k_no_object;
	}
}

VA(0x005ce7a0, 0x8)
void t_main_frame::on_find_previous()
{
	find_previous(true);
}

VA(0x005ce7b0, 0x9c)
void t_main_frame::on_find_selected_type()
{
	if (get_installed_expansion() < k_winds_of_war || m_view == NULL)
		return;

	t_editor_adv_object const* object;

	if (m_palette_is_active)
	{
		t_adv_object_palette_metagroup_window* window =
		    static_cast<t_adv_object_palette_metagroup_window*>(m_adv_object_palette_frame->get_client());

		if (window == NULL)
			return;
		object = window->get_selected_object();
	}
	else if (m_map_is_active)
	{
		int object_id = m_view->get_selected_object_id();

		if (object_id == k_no_object)
			return;

		t_editor_adventure_map const& adventure_map =
		    m_view->get_document()->get_campaign().get_map(m_view->get_map_id());

		object = &adventure_map.get_editor_object(object_id);
	}
	else
		return;
	if (object == NULL)
		return;
	if (set_find_type(*object) == k_type_is_selected)
		find_next(true);
}

// A box in a toolbar has the tooltip of its command.
VA(0x005ce850, 0x1b5)
BOOL t_main_frame::on_need_tooltip_text(UINT id, NMHDR* header, LRESULT* result)
{
	static std::map<int, int> commands;
	static bool               is_filled = false;

	if (!is_filled)
	{
		is_filled = true;
		commands[IDC_CHOICE_PLAYER] = ID_TOOLS_PLAYER;
		commands[IDC_FIND_OBJECT_TYPE] = ID_EDIT_FIND_OBJECT_TYPE;
	}

	int                          control_id = ::GetDlgCtrlID(reinterpret_cast<HWND>(header->idFrom));
	std::map<int, int>::iterator command = commands.find(control_id);

	if (commands.end() != command)
	{
		TOOLTIPTEXT* text = reinterpret_cast<TOOLTIPTEXT*>(header);
		UINT         old_id = text->hdr.idFrom;
		UINT         old_flags = text->uFlags;
		BOOL         is_handled;

		text->hdr.idFrom = (*command).second;
		text->uFlags &= ~TTF_IDISHWND;
		try
		{
			is_handled = SECWorkbook::OnToolTipText(id, header, result);
		}
		catch (...)
		{
			text->hdr.idFrom = old_id;
			text->uFlags = old_flags;
			throw;
		}
		text->hdr.idFrom = old_id;
		text->uFlags = old_flags;
		return is_handled;
	}
	return SECWorkbook::OnToolTipText(id, header, result);
}

namespace
{
	void set_tool_bar_font(CWnd& window)
	{
		HFONT  font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
		WPARAM param = reinterpret_cast<WPARAM>(font);

		window.SendMessage(WM_SETFONT, param);
	}
}

VA(0x005cea20, 0x15f)
LRESULT t_main_frame::on_tool_bar_window_notify(WPARAM wParam, LPARAM lParam)
{
	UINT       code = HIWORD(wParam);
	UINT       id = LOWORD(wParam);
	CComboBox* box = static_cast<CComboBox*>(CWnd::FromHandle(reinterpret_cast<HWND>(lParam)));

	switch (id)
	{
	case IDC_CHOICE_PLAYER:
		if (code == SECWndBtn::WndInit)
		{
			set_tool_bar_font(*box);
			insert_item(*box, k_gray_player_name_str, k_player_gray);

			t_player_color player = k_player_red;

			while (player < k_max_players)
			{
				insert_item(*box, get_editor_player_name(player), player);
				enum_incr(player);
			}
			select_item(*box, t_map_window::get_player());
		}
		break;
	case IDC_FIND_OBJECT_TYPE:
		if (code == SECWndBtn::WndInit && get_installed_expansion() >= k_winds_of_war)
		{
			set_tool_bar_font(*box);
			box->ResetContent();

			int index = 0;

			for (std::vector<std::string>::const_iterator name = m_object_names.begin(); m_object_names.end() != name;
			     name++)
			{
				insert_item(*box, *name, index);
				index++;
			}
			select_item(*box, m_find_index);
		}
		break;
	}
	return 0;
}

// The window that sent the command.
inline HWND t_main_frame::get_sending_window()
{
	return reinterpret_cast<HWND>(GetCurrentMessage()->lParam);
}

VA(0x005ceb80, 0x44)
void t_main_frame::on_find_object_type_changed()
{
	CComboBox* box = static_cast<CComboBox*>(FromHandle(get_sending_window()));

	set_find_index(box->GetItemData(box->GetCurSel()));
}

VA(0x005cebd0, 0x3e)
void t_main_frame::on_player_box_changed()
{
	CComboBox* box = static_cast<CComboBox*>(FromHandle(get_sending_window()));

	t_map_window::set_player(static_cast<t_player_color>(box->GetItemData(box->GetCurSel())));
}

VA(0x005cec10, 0x7)
void t_main_frame::on_selection_tool()
{
	t_map_window::set_mode(k_map_window_select);
}

VA(0x005cec20, 0x1d)
void t_main_frame::on_update_selection_tool(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_mode() == k_map_window_select);
}

VA(0x005cec40, 0xa)
void t_main_frame::on_eraser()
{
	t_map_window::set_mode(k_map_window_erase);
}

VA(0x005cec50, 0x1e)
void t_main_frame::on_update_eraser(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_mode() == k_map_window_erase);
}

VA(0x005cec70, 0xa)
void t_main_frame::on_terrain_tool()
{
	t_map_window::set_mode(k_map_window_terrain);
}

VA(0x005cec80, 0x20)
void t_main_frame::on_update_terrain_tool(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_mode() == k_map_window_terrain);
}

VA(0x005ceca0, 0xa)
void t_main_frame::on_elevation_tool()
{
	t_map_window::set_mode(k_map_window_elevation);
}

VA(0x005cecb0, 0x20)
void t_main_frame::on_update_elevation_tool(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_mode() == k_map_window_elevation);
}

VA(0x005cecd0, 0xa)
void t_main_frame::on_road_tool()
{
	t_map_window::set_mode(k_map_window_road);
}

VA(0x005cece0, 0x20)
void t_main_frame::on_update_road_tool(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_mode() == k_map_window_road);
}

VA(0x005ced00, 0xa)
void t_main_frame::on_rock_terrain_tool()
{
	t_map_window::set_mode(k_map_window_rock_terrain);
}

VA(0x005ced10, 0x20)
void t_main_frame::on_update_rock_terrain_tool(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_mode() == k_map_window_rock_terrain);
}

VA(0x005ced30, 0x15)
void t_main_frame::on_forest_mountain_tool()
{
	if (get_installed_expansion() >= k_winds_of_war)
		t_map_window::set_mode(k_map_window_obstacles);
}

VA(0x005ced50, 0x34)
void t_main_frame::on_update_forest_mountain_tool(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(get_installed_expansion() >= k_winds_of_war);
	pCmdUI->SetRadio(t_map_window::get_mode() == k_map_window_obstacles);
}

VA(0x005ced90, 0x1ab)
void t_main_frame::on_mouse_at(t_campaign_view& view, t_map_point_2d const& point)
{
	m_mouse_view = &view;

	std::string text = k_row_coordinate_label_str;

	text += format_string("%i", point.row + 1);
	m_status_bar->SetPaneText(k_row_pane, text.c_str());
	text = k_column_coordinate_label_str;
	text += format_string("%i", point.column + 1);
	m_status_bar->SetPaneText(k_column_pane, text.c_str());
}

VA(0x005cef40, 0x79)
void t_main_frame::on_mouse_left(t_campaign_view& view)
{
	if (&view == m_mouse_view)
	{
		m_mouse_view = NULL;
		m_status_bar->SetPaneText(k_row_pane, k_row_coordinate_label_str.c_str());
		m_status_bar->SetPaneText(k_column_pane, k_column_coordinate_label_str.c_str());
	}
}

VA(0x005cefc0, 0x17f)
void t_main_frame::show_map(t_campaign_view& view, int map_id)
{
	int         level = view.get_view_level();
	std::string text = k_level_coordinate_label_str;

	text += format_string("%i", level + 1);
	m_status_bar->SetPaneText(k_level_pane, text.c_str());

	t_screen_rect rect = view.get_view_rect();

	m_mini_map_window->set_map(*view.get_document(), map_id, rect.top_left(), rect.size(), level);
	m_obstacle_tool_options->set_document(*view.get_document());
}

inline void t_main_frame::clear_map()
{
	m_status_bar->SetPaneText(k_level_pane, k_level_coordinate_label_str.c_str());
	m_mini_map_window->clear();
	m_obstacle_tool_options->clear_document();
}

VA(0x005cf140, 0xcc)
void t_main_frame::on_activated(t_campaign_view& view, bool activated)
{
	if (activated && &view != m_view)
	{
		if (m_view != NULL)
			m_view->get_document()->get_body().remove_viewer(*this);
		m_view = &view;
		m_view->get_document()->get_body().add_viewer(*this);

		int map_id = view.get_map_id();

		if (map_id != k_no_map)
			show_map(view, map_id);
		else
			clear_map();
	}
}

VA(0x005cf210, 0x7b)
void t_main_frame::on_destroyed(t_campaign_view& view)
{
	if (m_view == &view)
	{
		m_view->get_document()->get_body().remove_viewer(*this);
		m_view = NULL;
		clear_map();
	}
}

VA(0x005cf290, 0x175)
void t_main_frame::on_add_second_level()
{
	if (get_installed_expansion() < k_winds_of_war || m_view == NULL)
		return;

	t_editor_adventure_map const& adventure_map =
	    m_view->get_document()->get_campaign().get_map(m_view->get_map_id());

	switch (adventure_map.get_num_levels())
	{
	case 1:
		switch (MessageBox(k_query_create_second_level_str.c_str(), k_caption_create_second_level_str.c_str(),
		                   MB_OKCANCEL))
		{
		case IDOK:
			m_view->set_num_levels(2);
			break;
		}
		break;
	case 2:
		switch (MessageBox(k_query_destroy_second_level_str.c_str(), k_caption_destroy_second_level_str.c_str(),
		                   MB_OKCANCEL))
		{
		case IDOK:
			if (m_view->get_view_level() == k_map_level_underground)
				on_view_level_changed(*m_view, k_map_level_surface);
			if (m_find_start_id != k_no_object
			    && adventure_map.get_object_pos(m_find_start_id).level == k_map_level_underground)
				m_find_start_id = k_no_object;
			m_view->set_num_levels(1);
			break;
		}
		break;
	}
}

VA(0x005cf410, 0xab)
void t_main_frame::on_update_add_second_level(CCmdUI* pCmdUI)
{
	if (get_installed_expansion() < k_winds_of_war)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	t_editor_adventure_map const& adventure_map =
	    m_view->get_document()->get_campaign().get_map(m_view->get_map_id());

	switch (adventure_map.get_num_levels())
	{
	case 1:
		pCmdUI->SetText(k_caption_create_second_level_str.c_str());
		break;
	case 2:
		pCmdUI->SetText(k_caption_destroy_second_level_str.c_str());
		break;
	}
}

VA(0x005cf4c0, 0x36)
void t_main_frame::on_view_moved(t_campaign_view& view, t_screen_point const& pos)
{
	if (&view == m_view)
	{
		m_mini_map_window->move_view(pos);
		m_view->move_view(pos);
	}
	else
		view.move_view(pos);
}

VA(0x005cf500, 0x1f)
void t_main_frame::on_view_moved(t_mini_map_window& window, t_screen_point const& pos)
{
	m_mini_map_window->move_view(pos);
	m_view->move_view(pos);
}

VA(0x005cf520, 0x2f)
void t_main_frame::on_view_resized(t_campaign_view& view, t_screen_point const& pos, t_screen_point const& size)
{
	if (&view == m_view)
		m_mini_map_window->resize_view(pos, size);
	view.resize_view(pos, size);
}

VA(0x005cf550, 0x1d7)
void t_main_frame::reset_adv_object_palettes()
{
	try
	{
		t_directory_changer directory_changer(m_directory.c_str());
		std::filebuf        file;

		if (file.open("default.aop", std::ios::in | std::ios::binary) != NULL)
			m_adv_object_palette_metagroup->read(file);
	}
	catch (t_constructor_failure<t_directory_changer> const&)
	{
	}
}

VA(0x005cf730, 0x14b)
void t_main_frame::on_view_level_changed(t_campaign_view& view, int level)
{
	if (&view == m_view)
	{
		std::string text = k_level_coordinate_label_str;

		text += format_string("%i", level + 1);
		m_status_bar->SetPaneText(k_level_pane, text.c_str());
		m_mini_map_window->set_view_level(level);
	}
	view.set_view_level(level);
}

VA(0x005cf880, 0x79)
void t_main_frame::on_map_selected(t_campaign_view& view, int map_id)
{
	view.select_map(map_id);
	if (&view == m_view)
	{
		if (map_id != k_no_map)
			show_map(view, map_id);
		else
			clear_map();
	}
}

VA(0x005cf900, 0x5)
void t_main_frame::OnDestroy()
{
	SECWorkbook::OnDestroy();
}

VA(0x005cf910, 0x27)
void t_main_frame::on_view_mini_map()
{
	ShowControlBar(m_mini_map_window.get(), (m_mini_map_window->GetStyle() & WS_VISIBLE) == 0, FALSE);
}

VA(0x005cf940, 0x24)
void t_main_frame::on_update_view_mini_map(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck((m_mini_map_window->GetStyle() & WS_VISIBLE) != 0);
}

VA(0x005cf970, 0x27)
void t_main_frame::on_view_object_palettes()
{
	ShowControlBar(m_adv_object_palette_frame.get(), (m_adv_object_palette_frame->GetStyle() & WS_VISIBLE) == 0,
	               FALSE);
}

VA(0x005cf9a0, 0x24)
void t_main_frame::on_update_view_object_palettes(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck((m_adv_object_palette_frame->GetStyle() & WS_VISIBLE) != 0);
}

VA(0x005cf9d0, 0x4a)
void t_main_frame::on_brush_size_changed(int old_size, int new_size)
{
	if (m_eraser_tool_options.get() != NULL)
	{
		m_eraser_tool_options->set_brush_size(new_size);
		m_terrain_tool_options->set_brush_size(new_size);
		m_road_tool_options->set_brush_size(new_size);
		m_rock_terrain_tool_options->set_brush_size(new_size);
		m_obstacle_tool_options->set_brush_size(new_size);
	}
}

VA(0x005cfa20, 0x17)
void t_main_frame::on_elevation_brush_size_changed(int old_size, int new_size)
{
	if (m_elevation_tool_options.get() != NULL)
		m_elevation_tool_options->set_brush_size(new_size);
}

VA(0x005cfa40, 0x17)
void t_main_frame::on_max_elevation_distance_changed(int old_distance, int new_distance)
{
	if (m_elevation_tool_options.get() != NULL)
		m_elevation_tool_options->set_max_distance(new_distance);
}

VA(0x005cfa60, 0x288)
void t_main_frame::on_mode_changed(t_map_window_mode old_mode, t_map_window_mode new_mode)
{
	if (m_tool_options_frame.get() == NULL)
		return;

	static std::bitset<k_map_window_mode_count> const& modes_with_options = get_modes_with_options();

	if (modes_with_options[new_mode])
	{
		t_shared_ptr<CWnd> dialog = get_tool_options(new_mode);
		CWnd*              old_dialog = m_tool_options_frame->get_client().get();

		m_tool_options_frame->set_client(dialog);
		dialog->ShowWindow(SW_SHOW);
		if (old_dialog != NULL)
			old_dialog->ShowWindow(SW_HIDE);
		if (!modes_with_options[old_mode])
			ShowControlBar(m_tool_options_frame.get(), m_shows_tool_options, FALSE);
	}
	else if (modes_with_options[old_mode])
	{
		m_shows_tool_options = (m_tool_options_frame->GetStyle() & WS_VISIBLE) != 0;
		if (m_shows_tool_options)
			ShowControlBar(m_tool_options_frame.get(), FALSE, FALSE);
		m_tool_options_frame->get_client()->ShowWindow(SW_HIDE);
		m_tool_options_frame->clear_client();
	}
}

VA(0x005cfcf0, 0x8a)
void t_main_frame::on_player_changed(t_player_color old_player, t_player_color new_player)
{
	POSITION          position = m_listControlBars.GetHeadPosition();
	SECCustomToolBar* bar;

	while ((bar = get_next_tool_bar(m_listControlBars, position)) != NULL)
	{
		int count = bar->GetBtnCount();

		for (int i = 0; i < count; i++)
		{
			SECStdBtn* button = bar->m_btns[i];

			if (button->m_nID == ID_TOOLS_PLAYER)
			{
				SECComboBtn* box = dynamic_cast<SECComboBtn*>(button);

				if (box != NULL)
					select_item(*box, new_player);
			}
		}
	}
}

VA(0x005cfd80, 0x17)
void t_main_frame::on_road_type_changed(t_road_type old_type, t_road_type new_type)
{
	if (m_road_tool_options.get() != NULL)
		m_road_tool_options->set_road_type(new_type);
}

VA(0x005cfda0, 0x17)
void t_main_frame::on_rock_terrain_type_changed(t_rock_terrain_type old_type, t_rock_terrain_type new_type)
{
	if (m_rock_terrain_tool_options.get() != NULL)
		m_rock_terrain_tool_options->set_rock_terrain_type(new_type);
}

VA(0x005cfdc0, 0x1c)
void t_main_frame::on_terrain_type_changed(t_terrain_type old_type, int old_subtype, t_terrain_type new_type,
                                           int new_subtype)
{
	if (m_terrain_tool_options.get() != NULL)
		m_terrain_tool_options->set_terrain_type(new_type, new_subtype);
}

VA(0x005cfde0, 0x8)
void t_main_frame::on_obstacle_brush_changed()
{
	m_mini_map_window->refresh();
}

VA(0x005cfdf0, 0x2b)
void t_main_frame::on_removing_adv_object(int map_id, int object_id)
{
	if (object_id == m_find_start_id)
	{
		find_previous(false);
		if (m_find_start_id == object_id)
			m_find_start_id = k_no_object;
	}
}

VA(0x005cfe20, 0x47)
void t_main_frame::on_removing_multiple_adv_objects(int map_id, t_vector_set<int> const& object_ids)
{
	for (t_vector_set<int>::const_iterator object_id = object_ids.begin(); object_ids.end() != object_id; object_id++)
		if (*object_id == m_find_start_id)
		{
			find_previous(false);
			if (m_find_start_id == *object_id)
				m_find_start_id = k_no_object;
			return;
		}
}

VA(0x005cfe70, 0x50)
void t_main_frame::paint_obstacles()
{
	if (get_installed_expansion() < k_winds_of_war)
		return;

	t_obstacle_paint_brush const* brush = t_map_window::get_obstacle_brush();

	if (brush == NULL || m_view == NULL)
		return;

	t_campaign_doc_body& body = m_view->get_document()->get_body();
	int                  map_id = m_view->get_map_id();

	body.paint_obstacles(*m_view->get_map_window(), map_id, *brush);
}

// Evidence: folded with the equal functions for the other tools below.
VA(0x005cfec0, 0xc)
void t_main_frame::on_brush_size_changed(t_eraser_tool_options_dialog& dialog, int size)
{
	t_map_window::set_brush_size(size);
}

VA(0x005cfed0, 0xc)
void t_main_frame::on_brush_size_changed(t_elevation_tool_options_dialog& dialog, int size)
{
	t_map_window::set_elevation_brush_size(size);
}

VA(0x005cfee0, 0xc)
void t_main_frame::on_max_distance_changed(t_elevation_tool_options_dialog& dialog, int distance)
{
	t_map_window::set_max_elevation_distance(distance);
}

void t_main_frame::on_brush_size_changed(t_road_tool_options_dialog& dialog, int size)
{
	t_map_window::set_brush_size(size);
}

VA(0x005cfef0, 0xc)
void t_main_frame::on_road_type_changed(t_road_tool_options_dialog& dialog, t_road_type type)
{
	t_map_window::set_road_type(type);
}

void t_main_frame::on_brush_size_changed(t_rock_terrain_tool_options_dialog& dialog, int size)
{
	t_map_window::set_brush_size(size);
}

VA(0x005cff00, 0xc)
void t_main_frame::on_rock_terrain_type_changed(t_rock_terrain_tool_options_dialog& dialog, t_rock_terrain_type type)
{
	t_map_window::set_rock_terrain_type(type);
}

void t_main_frame::on_brush_size_changed(t_terrain_tool_options_dialog& dialog, int size)
{
	t_map_window::set_brush_size(size);
}

VA(0x005cff10, 0x10)
void t_main_frame::on_terrain_type_changed(t_terrain_tool_options_dialog& dialog, t_terrain_type type, int subtype)
{
	t_map_window::set_terrain_type(type, subtype);
}

VA(0x005cff20, 0x10e)
void t_main_frame::on_view_tool_options()
{
	static std::bitset<k_map_window_mode_count> const& modes_with_options = get_modes_with_options();

	if (modes_with_options[t_map_window::get_mode()])
		ShowControlBar(m_tool_options_frame.get(), (m_tool_options_frame->GetStyle() & WS_VISIBLE) == 0, FALSE);
	else
		m_shows_tool_options = !m_shows_tool_options;
}

VA(0x005d0030, 0xff)
void t_main_frame::on_update_view_tool_options(CCmdUI* pCmdUI)
{
	static std::bitset<k_map_window_mode_count> const& modes_with_options = get_modes_with_options();

	pCmdUI->SetCheck(modes_with_options[t_map_window::get_mode()]
	                     ? (m_tool_options_frame->GetStyle() & WS_VISIBLE) != 0
	                     : m_shows_tool_options);
}

VA(0x005d0130, 0xf)
void t_main_frame::on_view_animation()
{
	t_map_window::set_enable_animation(!t_map_window::get_enable_animation());
}

VA(0x005d0140, 0x1d)
void t_main_frame::on_update_view_animation(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(t_map_window::get_enable_animation());
}

// The commands that choose a player.
static UINT const k_player_commands[k_player_color_count] = {
    ID_PLAYER_RED, ID_PLAYER_BLUE, ID_PLAYER_GREEN, ID_PLAYER_ORANGE, ID_PLAYER_PURPLE, ID_PLAYER_TEAL, ID_PLAYER_GRAY};

VA(0x005d0160, 0x16d)
void t_main_frame::on_player_tool()
{
	CMenu menu;

	if (menu.CreatePopupMenu())
	{
		if (!menu.AppendMenu(MF_STRING, k_player_commands[k_player_gray], k_gray_player_name_str.c_str()))
			return;
		for (t_player_color player = k_player_red; player < k_max_players; enum_incr(player))
			if (!menu.AppendMenu(MF_STRING, k_player_commands[player], get_editor_player_name(player).c_str()))
				return;

		CPoint pos;

		GetCursorPos(&pos);
		menu.TrackPopupMenu(TPM_RIGHTBUTTON, pos.x, pos.y, this);
	}
}

VA(0x005d02d0, 0x7)
void t_main_frame::on_player_red()
{
	t_map_window::set_player(k_player_red);
}

VA(0x005d02e0, 0x1d)
void t_main_frame::on_update_player_red(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_player() == k_player_red);
}

VA(0x005d0300, 0xa)
void t_main_frame::on_player_blue()
{
	t_map_window::set_player(k_player_blue);
}

VA(0x005d0310, 0x1e)
void t_main_frame::on_update_player_blue(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_player() == k_player_blue);
}

VA(0x005d0330, 0xa)
void t_main_frame::on_player_green()
{
	t_map_window::set_player(k_player_green);
}

VA(0x005d0340, 0x20)
void t_main_frame::on_update_player_green(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_player() == k_player_green);
}

VA(0x005d0360, 0xa)
void t_main_frame::on_player_orange()
{
	t_map_window::set_player(k_player_orange);
}

VA(0x005d0370, 0x20)
void t_main_frame::on_update_player_orange(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_player() == k_player_orange);
}

VA(0x005d0390, 0xa)
void t_main_frame::on_player_purple()
{
	t_map_window::set_player(k_player_purple);
}

VA(0x005d03a0, 0x20)
void t_main_frame::on_update_player_purple(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_player() == k_player_purple);
}

VA(0x005d03c0, 0xa)
void t_main_frame::on_player_teal()
{
	t_map_window::set_player(k_player_teal);
}

VA(0x005d03d0, 0x20)
void t_main_frame::on_update_player_teal(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_player() == k_player_teal);
}

VA(0x005d03f0, 0xa)
void t_main_frame::on_player_gray()
{
	t_map_window::set_player(k_player_gray);
}

VA(0x005d0400, 0x20)
void t_main_frame::on_update_player_gray(CCmdUI* pCmdUI)
{
	pCmdUI->SetRadio(t_map_window::get_player() == k_player_gray);
}

VA(0x005d0420, 0x60)
LRESULT t_main_frame::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case k_message_map_activated:
		m_map_is_active = true;
		m_palette_is_active = false;
		return 0;
	case k_message_palette_deactivated:
		m_palette_is_active = false;
		return 0;
	case k_message_palette_activated:
		m_palette_is_active = true;
		m_map_is_active = false;
		return 0;
	case k_message_map_deactivated:
		m_map_is_active = false;
		return 0;
	}
	return SECWorkbook::WindowProc(message, wParam, lParam);
}

// The window with the focus gets the commands of the clipboard first.
VA(0x005d0480, 0x83)
BOOL t_main_frame::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	if ((nID == ID_EDIT_CUT || nID == ID_EDIT_COPY || nID == ID_EDIT_PASTE || nID == ID_PASTE_OBJECT)
	    && (nCode == CN_UPDATE_COMMAND_UI || nCode == CN_COMMAND))
	{
		CWnd* focus = GetFocus();

		if (focus != NULL && focus->OnCmdMsg(nID, nCode, pExtra, pHandlerInfo))
			return TRUE;
	}
	return SECWorkbook::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}
