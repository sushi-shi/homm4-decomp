// The dialog of the schools of magic, where the player chooses one of two skills and pays for
// each hero that learns it.
#ifndef DIALOG_SCHOOL_OF_MAGIC_H
#define DIALOG_SCHOOL_OF_MAGIC_H

#include <string>
#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "skill.h"
#include "window.h"

class t_adventure_frame;
class t_army;
class t_button;
class t_creature_select_window;
class t_creature_stack;
class t_hero;
class t_player;
class t_single_use_object;
class t_text_window;

class t_dialog_school_of_magic : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_close
	};

	t_dialog_school_of_magic(t_adventure_frame* frame);

	// Without a result type in the original too, so that it returns int.
	init_dialog(std::vector<t_hero*> const& heroes, t_single_use_object const& object, t_army* army,
	            t_skill_type first_skill, t_skill_type second_skill);

	virtual void close_dialog();

protected:
	void buy_clicked(t_button* button);
	void choose_skill(t_button* button, int index);
	void close_clicked(t_button* button);
	void create_skill_toggle_buttons(t_screen_rect rect, t_skill skill, t_window* parent, int index);
	void hero_selection_change(t_creature_select_window* window, t_creature_stack* creature);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_button*                    m_buy_button;
	t_text_window*               m_cost_window;
	int                          m_cost;
	t_creature_select_window*    m_hero_window;
	t_single_use_object const*   m_object;
	int                          m_gold; // of the player
	t_player*                    m_player;
	std::string                  m_rejected_text; // Dead in retail (never used)
	t_skill_type                 m_skills[2];
	t_button_group               m_skill_buttons;
	t_cached_ptr<t_bitmap_group> m_skill_frames;
	int                          m_skill_index; // of the chosen one
}; // SIZE(t_dialog_school_of_magic, 0x124)

#endif
