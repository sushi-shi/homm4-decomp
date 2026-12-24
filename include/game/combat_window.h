// The window in which a combat takes place.
//
// Evidence: partial. The type information of the executable has more bases, and only the member and the functions that
// t_dialog_combat_options uses are declared.
#ifndef COMBAT_WINDOW_H
#define COMBAT_WINDOW_H

#include "combat_context.h"
#include "counted_ptr.h"
#include "window.h"

class t_combat_window : public t_window
{
public:
	t_counted_ptr<t_combat_context> get_context() const
	{
		return m_context;
	}
	void load_game();
	void new_game();
	bool save_game(); // false if the player has canceled it

private:
	unsigned char                   m_unknown_c4[0x7c];
	t_counted_ptr<t_combat_context> m_context;
};

#endif
