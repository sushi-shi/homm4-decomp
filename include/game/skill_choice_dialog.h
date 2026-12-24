// Lets the player choose the skill that a hero learns on a new level.
//
// Evidence: the constructor describes every member; the debug map has the names of the functions.
#ifndef SKILL_CHOICE_DIALOG_H
#define SKILL_CHOICE_DIALOG_H

#include <vector>

#include "bitmap_group.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "skill.h"
#include "window.h"

class t_adventure_map;
class t_button;
class t_hero;
class t_network_message;
class t_skill_icon;
class t_text_window;

class t_skill_choice_dialog : public t_window
{
public:
	t_skill_choice_dialog(t_hero& hero, t_window* parent, t_adventure_map const& map);

	t_skill const& get_choice() const
	{
		return m_choice;
	}

protected:
	enum
	{
		k_row_count = 5,   // a primary skill has a row
		k_column_count = 4
	};

	void choose_skill(t_button* button, int index);
	void close_click(t_button* button)
	{
		close(true);
	}
	void set_skill(t_skill const& skill);
	void set_skill_icons(t_skill_mastery const* skills);

	std::vector<t_skill>         m_choices;
	t_window*                    m_highlight; // of the icon of the choice
	t_skill                      m_choice;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_cached_ptr<t_bitmap_group> m_skill_frames;
	t_hero*                      m_hero;
	t_button_group               m_buttons;
	t_skill_icon*                m_icons[k_row_count][k_column_count];
	t_text_window*               m_level_window;
	t_text_window*               m_damage_window;
	t_text_window*               m_hit_points_window;
};

void receive_skill_choice(t_network_message* message, t_window* parent, t_adventure_map* map);

#endif
