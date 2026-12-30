// The dialog of the beastmaster's hut, which teaches a skill to each hero that the player selects.
#ifndef DIALOG_BEASTMASTER_H
#define DIALOG_BEASTMASTER_H

#include <string>
#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "skill_type.h"
#include "window.h"

class t_adventure_frame;
class t_button;
class t_creature_select_window;
class t_creature_stack;
class t_hero;
class t_stationary_adventure_object;

class t_dialog_beastmaster : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_close,
		k_result_learn
	};

	t_dialog_beastmaster(std::vector<t_hero*> const& heroes, t_skill_type skill, std::string const& text,
	                     t_adventure_frame* frame, t_stationary_adventure_object const& object);

	std::vector<t_hero*> get_selected_heroes() const
	{
		return m_selected_heroes;
	}

	virtual void close_dialog();

protected:
	void close_clicked(t_button* button);
	void learn_clicked(t_button* button);
	void selection_change(t_creature_select_window* window, t_creature_stack* creature);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	std::vector<t_hero*>         m_heroes;
	std::vector<t_hero*>         m_selected_heroes;
	t_button*                    m_learn_button;
	t_creature_select_window*    m_hero_window;
	t_skill_type                 m_skill;
}; // SIZE(t_dialog_beastmaster, 0x100)

#endif
