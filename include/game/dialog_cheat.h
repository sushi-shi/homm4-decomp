// The line at the middle of the screen where the player types a cheat.
#ifndef DIALOG_CHEAT_H
#define DIALOG_CHEAT_H

#include "counted_ptr.h"
#include "text_edit_window.h"
#include "window.h"

class t_adventure_map;

class t_dialog_cheat : public t_window
{
public:
	t_dialog_cheat(t_window* window, t_adventure_map* map);

private:
	void cheat_input_change(t_text_edit_window* window);
	void cheat_input_finished(t_text_edit_window* window);
	void do_cheat(int command);

	t_counted_ptr<t_text_edit_window> m_edit_window;
	t_window*                         m_window; // of the adventure map: carries out the cheats
	t_adventure_map*                  m_map;
}; // SIZE(t_dialog_cheat, 0xd0)

#endif
