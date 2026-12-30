// The ring with the portrait of a creature that fights. The right button shows
// the creature's dialog.
#ifndef COMBAT_CREATURE_ICON_H
#define COMBAT_CREATURE_ICON_H

#include "combat_creature.h"
#include "counted_ptr.h"
#include "creature_icon_window.h"

class t_combat_window;

class t_combat_creature_icon : public t_creature_icon_window
{
public:
	t_combat_creature_icon(t_screen_rect const& rect, t_window* parent, t_combat_window* combat_window);

	void         clear_creature();
	virtual void right_button_up(t_mouse_event const& event);
	void         set_creature(t_combat_creature const* creature, bool as_living);

protected:
	t_counted_const_ptr<t_combat_creature> m_creature; // NULL while the ring is empty
	t_combat_window*                       m_combat_window;
}; // SIZE(t_combat_creature_icon, 0xdc)

#endif
