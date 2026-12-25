// The dialog of an army, together with a second one next to it.
#ifndef ARMY_DIALOG_H
#define ARMY_DIALOG_H

#include "adv_map_point.h"
#include "army.h"
#include "army_dialog_base.h"
#include "army_list_window.h"
#include "counted_ptr.h"
#include "handler.h"

#include <map>

class t_army_dialog : public t_army_dialog_base
{
public:
	t_army_dialog(t_army* army, t_army* other_army, t_adventure_frame* frame, int slot);

	void         set_enemy_attack_handler(t_handler handler);
	void         trigger_events();
	virtual void on_armies_changed();

protected:
	void         army_down_clicked(t_button* button);
	void         army_up_clicked(t_button* button);
	void         check_for_allied_and_graveyard();
	virtual void close_creature_windows();
	void         drop_graveyard_artifacts();
	void         enemy_attack_handler();
	virtual void get_artifact_pile_position(t_adv_map_point& point, t_counted_ptr<t_adv_artifact_pile>& pile);
	virtual void get_transfer_costs(int& creature_cost, int& army_cost) const;
	virtual void on_close();
	void         select_army(t_army* army);
	void         setup_temp_army();
	void         update_scroll_buttons(int limits);
	void         validate_allied_graveyard_drag_drop(
		t_creature_array_window::t_drag_drop_validate_data const& data, bool& is_valid,
		t_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&> handler);
	void         validate_graveyard_drag_drop(t_creature_array_window::t_drag_drop_validate_data const& data, bool& is_valid);

	typedef std::map<t_counted_ptr<t_army>, t_counted_ptr<t_army> > t_army_map;

	t_counted_ptr<t_army>             m_main_army;
	t_counted_ptr<t_button>           m_army_up_button;
	t_counted_ptr<t_button>           m_army_down_button;
	t_counted_ptr<t_army_list_window> m_army_list;
	t_handler                         m_enemy_attack_handler;
	bool                              m_is_closing_creature_windows;
	bool                              m_is_closing;
	t_counted_ptr<t_army>             m_temp_army; // takes what leaves the army; not on the map yet
	t_adv_map_point                   m_temp_army_position;
	t_army_map                        m_other_armies; // which army was next to each one that was seen
}; // SIZE(t_army_dialog, 0x344)

#endif
