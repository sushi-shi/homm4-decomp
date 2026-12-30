// The dialog of an altar, where one hero of the army learns more of a primary skill.
#ifndef DIALOG_ALTAR_H
#define DIALOG_ALTAR_H

#include <string>
#include <vector>

#include "fixed_ints.h"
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
class t_player;
class t_stationary_adventure_object;

class t_dialog_altar : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result : i32 // what run_modal() returns
	{
		k_result_cancel,
		k_result_ok
	};

	t_dialog_altar(t_adventure_frame* frame);

	// Without a result type in the original too, where it was int: it sets no result, and nothing reads one.
	void init_dialog(std::vector<t_hero*> const& heroes, t_player* player, t_skill_type skill,
	            t_stationary_adventure_object* altar);

	virtual void close_dialog();

protected:
	void cancel_click(t_button* button);
	void close_click(t_button* button);
	void hero_selection_change(t_creature_select_window* window, t_creature_stack* creature);

	t_cached_ptr<t_bitmap_group>   m_bitmaps;
	t_creature_select_window*      m_hero_window;
	t_hero*                        m_hero; // the selected one
	t_player*                      m_player;
	std::string                    m_skill_text;
	t_stationary_adventure_object* m_altar;
	i32                            m_hero_index;
	t_skill_type                   m_skill;
};

#endif
