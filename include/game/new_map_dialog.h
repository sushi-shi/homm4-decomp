// The dialog that shows the maps and the campaigns of a folder.
#ifndef NEW_MAP_DIALOG_H
#define NEW_MAP_DIALOG_H

#include <string>
#include <vector>

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "handler.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "scrollbar.h"
#include "text_window.h"
#include "toggle_button.h"
#include "window.h"
#include "window_rect.h"

class t_adventure_map;
class t_bitmap_group_cache;
class t_campaign_file_header;
class t_external_string;
class t_map_header;
class t_new_map_dialog;

// What a line of the dialog shows: a map, a campaign or a folder.
//
// Evidence: the functions stand in the table of virtual functions in the order of the alphabet.
class t_new_map_file_info : public t_counted_object
{
public:
	bool is_folder() const
	{
		return get_file_header_ptr() == NULL;
	}

	virtual std::string const&            get_description() const = 0;
	virtual t_campaign_file_header*       get_file_header_ptr() = 0;
	virtual t_campaign_file_header const* get_file_header_ptr() const = 0; // NULL for a folder
	virtual std::string const&            get_file_name() const = 0;
	virtual std::string const&            get_loss_condition() const = 0;
	virtual std::string const&            get_name() const = 0;
	virtual int                           get_number_of_maps() const = 0;
	virtual std::string const&            get_victory_condition() const = 0;
}; // SIZE(t_new_map_file_info, 0x8)

// The texts of a line. A line has them twice, for its two pictures.
struct t_new_map_line
{
	// A column that is not shown has a negative place.
	void set_columns(int name_width, int size_x, int players_x, int humans_x, int allies_x, int difficulty_x, int map_type_x,
	                 int column_width);

	t_counted_ptr<t_text_window> name;
	t_counted_ptr<t_text_window> size;
	t_counted_ptr<t_text_window> players;
	t_counted_ptr<t_text_window> humans;
	t_counted_ptr<t_text_window> allies;
}; // SIZE(t_new_map_line, 0x14)

class t_new_map_item
{
public:
	t_new_map_item(t_new_map_dialog* dialog, t_cached_ptr<t_bitmap_group> map_type_icons);

	void init(t_screen_point point, t_window* parent, t_button_group& group, t_screen_rect rect, int name_x, int index,
	          t_handler_1<int> click_handler, t_handler_1<int> double_click_handler, int column_width);
	void set(t_new_map_file_info const& info);
	void set_columns(int name_width, int size_x, int players_x, int humans_x, int allies_x, int difficulty_x, int map_type_x,
	                 int column_width);
	void set_highlighted(bool highlighted);
	void set_visible(bool visible);

protected:
	void                  clicked(t_button* button);
	void                  double_clicked(t_button* button);
	t_bitmap_layer const* get_map_type_icon(t_map_header const& header) const;

	int                                  m_index;
	t_counted_ptr<t_window>              m_normal_window;
	t_counted_ptr<t_window>              m_highlighted_window;
	t_new_map_line                       m_normal_line;
	t_new_map_line                       m_highlighted_line;
	t_counted_ptr<t_toggle_button>       m_button;
	t_handler_1<int>                     m_click_handler;
	t_handler_1<int>                     m_double_click_handler;
	t_counted_ptr<t_bitmap_layer_window> m_difficulty_window;
	t_counted_ptr<t_bitmap_layer_window> m_map_type_window;
	t_cached_ptr<t_bitmap_group>         m_map_type_icons;
	t_new_map_dialog*                    m_dialog;
}; // SIZE(t_new_map_item, 0x54)

// Evidence for m_loss_button and m_victory_button: version 1.0 sorts by the two conditions as well
// (the debug build names t_sort_loss and t_sort_victory) and has a place for each of their columns,
// always hidden. The members stand in the order of the alphabet.
class t_new_map_dialog : public t_window
{
public:
	// The dialog starts the map itself if only_select is not set.
	t_new_map_dialog(t_window* parent, bool only_select);

	t_counted_ptr<t_adventure_map> get_adventure_map() const
	{
		return m_adventure_map;
	}
	t_bitmap_layer const*   get_difficulty_icon(int difficulty) const;
	t_campaign_file_header& get_file_header();
	std::string             get_file_name();
	bool                    showing_difficulty()
	{
		return m_show_difficulty;
	}
	bool showing_map_type()
	{
		return m_show_map_type;
	}

protected:
	enum t_sort_order
	{
		k_sort_allies,
		k_sort_difficulty,
		k_sort_humans,
		k_sort_name,
		k_sort_players,
		k_sort_size,
		k_sort_map_type,
		k_sort_order_count
	};

	void             begin(t_button* button);
	void             cancel(t_button* button);
	void             create_controls();
	t_toggle_button* create_toggle_button(std::string const& name, t_screen_point origin, t_sort_order order, t_window* parent);
	void             file_clicked(int line);
	void             file_double_clicked(int line);
	void             file_scroll(t_scrollbar* scrollbar, int position);
	t_screen_point   find_location(std::string const& name) const;
	void             read_directory(std::string const& path);
	void             scenario_details(t_button* button);
	void             set_columns();
	void             set_highlight(int line);
	void             set_top_line(int line);
	void             sort_maps(t_button* button, t_sort_order order);

	t_counted_ptr<t_adventure_map>                    m_adventure_map;
	t_counted_ptr<t_toggle_button>                    m_allies_button;
	t_cached_ptr<t_bitmap_group>                      m_bitmaps;
	// Evidence: m_background and m_grid are of the type t_window. With a t_bitmap_layer_window
	// for either one Complete and the Chinese edition get another create_controls.
	t_counted_ptr<t_window>                           m_background;
	t_counted_ptr<t_button>                           m_begin_button;
	int                                               m_column_width;
	t_counted_ptr<t_toggle_button>                    m_difficulty_button;
	t_cached_ptr<t_bitmap_group>                      m_difficulty_icons;
	t_button_group                                    m_file_buttons;
	t_button_group                                    m_header_buttons;
	t_counted_ptr<t_scrollbar>                        m_scrollbar;
	std::string                                       m_folder; // ends with a backslash
	std::vector<t_counted_ptr<t_new_map_file_info> >  m_folder_entries;
	t_counted_ptr<t_window>                           m_grid;
	t_counted_ptr<t_toggle_button>                    m_humans_button;
	t_counted_ptr<t_toggle_button>                    m_players_button;
	t_screen_rect                                     m_line_rect; // of the first line, in the grid
	std::vector<t_new_map_item>                       m_items;     // the lines that are shown
	t_counted_ptr<t_toggle_button>                    m_loss_button; // Dead in retail (never read): of a column that was never shown
	t_counted_ptr<t_toggle_button>                    m_name_button;
	t_counted_ptr<t_toggle_button>                    m_map_type_button;
	t_cached_ptr<t_bitmap_group>                      m_map_type_icons;
	bool                                              m_only_select;
	t_counted_ptr<t_text_window>                      m_description_window;
	t_counted_ptr<t_window>                           m_unknown_178;   // Dead in retail (never read): the constructor clears it, nothing names it
	int                                               m_selected_item; // among the files
	bool                                              m_show_allies;
	bool                                              m_show_difficulty;
	bool                                              m_show_humans;
	bool                                              m_show_map_type;
	bool                                              m_show_players;
	bool                                              m_show_size;
	t_counted_ptr<t_toggle_button>                    m_size_button;
	t_sort_order                                      m_sort_order;      // after a folder has been read
	t_sort_order                                      m_last_sort_order; // a second click on it turns the order round
	t_button_group                                    m_unknown_194;     // Dead in retail (never used): the constructor shows it, nothing names it
	t_window_list                                     m_vertical_lines;
	t_counted_ptr<t_toggle_button>                    m_victory_button; // Dead in retail (never read): of a column that was never shown
	int                                               m_top_line;
}; // SIZE(t_new_map_dialog, 0x1b8)

inline t_campaign_file_header& t_new_map_dialog::get_file_header()
{
	assert(m_folder_entries[m_selected_item]->get_file_header_ptr() != NULL);
	return *m_folder_entries[m_selected_item]->get_file_header_ptr();
}

inline std::string t_new_map_dialog::get_file_name()
{
	return m_folder + m_folder_entries[m_selected_item]->get_file_name();
}

extern t_bitmap_group_cache const k_new_map_bitmaps;
extern t_external_string const    k_text_cancel;
extern t_external_string const    k_text_next;
extern t_external_string const    k_text_parent_folder;

#endif
