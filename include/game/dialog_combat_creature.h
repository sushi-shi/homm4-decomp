// The popup with everything about a creature in a battle: its portrait, its numbers and the spells on it.
#ifndef DIALOG_COMBAT_CREATURE_H
#define DIALOG_COMBAT_CREATURE_H

#include "counted_ptr.h"
#include "popup_window.h"

class t_battlefield;
class t_combat_creature;

class t_dialog_combat_creature : public t_popup_window
{
public:
	// The popup stands beside the point and within the rectangle of the parent.
	t_dialog_combat_creature(t_combat_creature const* creature, t_counted_ptr<t_battlefield> battlefield,
	                         t_screen_point const& point, t_window* parent, t_screen_rect const& rect);

private:
	unsigned char m_unknown_cc[0x140 - 0xcc];
};

#endif
