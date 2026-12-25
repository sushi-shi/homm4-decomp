// The dialog that chooses which details the list of maps shows for a new game.
#ifndef NEW_GAME_DETAILS_H
#define NEW_GAME_DETAILS_H

#include <string>

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "dialog_box.h"

class t_new_game_details_dialog : public t_dialog_box
{
public:
	t_new_game_details_dialog(bool show_size, bool show_difficulty, bool show_players, bool show_human_players,
	                          bool show_allies, bool show_map_type, t_window* parent);

	bool allies_checked() const
	{
		return m_show_allies;
	}
	bool difficulty_checked() const
	{
		return m_show_difficulty;
	}
	bool humans_checked() const
	{
		return m_show_human_players;
	}
	// The name is that of an older check box, "Number of Maps". This is the one of the type of the map.
	bool number_of_maps_checked() const
	{
		return m_show_map_type;
	}
	bool players_checked() const
	{
		return m_show_players;
	}
	bool size_checked() const
	{
		return m_show_size;
	}

protected:
	// One line: an icon, a check box that changes the flag and a text.
	void add_item(std::string const& name, bool* flag, std::string const& text, t_bitmap_group* layout);
	void button_clicked(t_button* button, bool* flag);

	t_cached_ptr<t_bitmap_group> m_icons;
	bool                         m_show_size;
	bool                         m_show_difficulty;
	bool                         m_unknown_102; // not used; perhaps the older "Number of Maps", which is not proven
	bool                         m_show_map_type;
	bool                         m_show_players;
	bool                         m_show_human_players;
	bool                         m_show_allies;
};

#endif
