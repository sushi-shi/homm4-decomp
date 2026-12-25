// The options dialog of the adventure map.
#ifndef OPTIONS_DIALOG_H
#define OPTIONS_DIALOG_H

#include "button_group.h"
#include "dialog_options_base.h"

class t_external_string;

class t_options_dialog : public t_dialog_options_base
{
public:
	explicit t_options_dialog(t_window* parent);

	bool get_screen_mode() const
	{
		return m_full_screen;
	}
	int get_resolution() const // the width
	{
		return m_resolution;
	}

protected:
	void         adventure_animations_clicked(t_button* button);
	void         army_speed_change(t_scrollbar* scrollbar, int position);
	void         coordinates_clicked(t_button* button);
	void         create_checkboxes();
	void         create_scrollbars();
	void         enemy_speed_change(t_scrollbar* scrollbar, int position);
	void         full_screen_clicked(t_button* button);
	void         move_army_reminder_clicked(t_button* button);
	virtual void ok_clicked(t_button* button);
	void         quick_combat_clicked(t_button* button);
	void         resolution_clicked(t_button* button, int width);
	void         show_move_path_clicked(t_button* button);

	int            m_army_speed;
	t_text_window* m_army_speed_text;
	t_text_window* m_enemy_speed_text;
	int            m_enemy_speed;
	bool           m_full_screen;
	bool           m_army_movement_reminder;
	bool           m_quick_combat;
	int            m_resolution; // the width
	t_button_group m_resolution_buttons;
	bool           m_show_adventure_animations;
	bool           m_show_coordinates;
	bool           m_show_move_path;
}; // SIZE(t_options_dialog, 0x118)

extern t_external_string const k_text_ok;

#endif
