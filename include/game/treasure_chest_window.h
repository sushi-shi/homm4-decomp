// The window in which the player chooses the gold or the experience of a treasure chest. Only what the units matched so
// far use.
//
// Evidence: t_adv_treasure_chest::activate_trigger has the size, 0xec.
#ifndef TREASURE_CHEST_WINDOW_H
#define TREASURE_CHEST_WINDOW_H

#include "window.h"

class t_adv_treasure_chest;

class t_treasure_chest_window : public t_window
{
public:
	t_treasure_chest_window(t_window* parent, t_adv_treasure_chest* chest);

protected:
	virtual ~t_treasure_chest_window();

private:
	char m_unknown_c4[0x28];
};

#endif
