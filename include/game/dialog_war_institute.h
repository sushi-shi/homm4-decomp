// The dialog of the war institute, which teaches a skill to each hero that the player
// selects and takes gold for it.
#ifndef DIALOG_WAR_INSTITUTE_H
#define DIALOG_WAR_INSTITUTE_H

#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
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

class t_dialog_war_institute : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_close,
		k_result_buy
	};

	t_dialog_war_institute(t_adventure_frame* frame);

	std::vector<t_hero*> get_selected_heroes();
	// The heroes of the second list can learn here; the others are shown too, but
	// cannot be selected.
	void init_dialog(std::vector<t_hero*> const& heroes, std::vector<t_hero*> const& accepted_heroes,
	                 t_single_use_object const& object, t_army* army);

	virtual void close_dialog();

protected:
	void buy_clicked(t_button* button);
	void close_clicked(t_button* button);
	void selection_change(t_creature_select_window* window, t_creature_stack* creature);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_button*                    m_buy_button;
	t_text_window*               m_cost_window;
	int                          m_cost;
	std::vector<t_hero*>         m_heroes; // Dead in retail (never used)
	t_creature_select_window*    m_hero_window;
	int                          m_gold; // of the player
	t_player*                    m_player;
	t_single_use_object const*   m_object;
	std::vector<t_hero*>         m_selected_heroes;
	std::vector<t_hero*>         m_rejected_heroes; // Dead in retail (never used)
}; // SIZE(t_dialog_war_institute, 0x120)

#endif
