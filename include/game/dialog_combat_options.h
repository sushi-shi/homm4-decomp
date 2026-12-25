// The options dialog of the combat: what the combat shows, and the buttons for a new game,
// loading, saving and quitting.
#ifndef DIALOG_COMBAT_OPTIONS_H
#define DIALOG_COMBAT_OPTIONS_H

#include "dialog_options_base.h"

class t_basic_dialog;
class t_combat_window;

class t_dialog_combat_options : public t_dialog_options_base
{
public:
	explicit t_dialog_combat_options(t_combat_window* window);

	virtual void ok_clicked(t_button* button);

protected:
	void load_game_clicked(t_button* button);
	void new_game_clicked(t_button* button);
	void quit_clicked(t_basic_dialog* dialog, t_button* button);
	void quit_game_clicked(t_button* button);
	void save_and_quit_clicked(t_basic_dialog* dialog, t_button* button);
	void save_game_clicked(t_button* button);

	t_combat_window* m_combat_window;
	t_toggle_button* m_show_combat_grid;
	t_toggle_button* m_show_damage;
	t_toggle_button* m_show_deaths;
	t_toggle_button* m_show_movement_shading;
	t_toggle_button* m_show_other_text;
}; // SIZE(t_dialog_combat_options, 0x104)

#endif
