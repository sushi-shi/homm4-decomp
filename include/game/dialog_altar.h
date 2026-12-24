// The dialog of an altar: the player selects the hero who learns there. Only what the units matched so far use.
//
// Evidence: the constructor 0x0066cde0 has the bases and the frame; t_adv_altar::activate_trigger has the size, 0xfc.
#ifndef DIALOG_ALTAR_H
#define DIALOG_ALTAR_H

#include <vector>

#include "adventure_frame_listener.h"
#include "skill_type.h"
#include "window.h"

class t_hero;
class t_player;
class t_stationary_adventure_object;

class t_dialog_altar : public t_window, public t_adventure_frame_listener
{
public:
	t_dialog_altar(t_adventure_frame* frame);

	int init_dialog(std::vector<t_hero*> const& heroes, t_player* player, t_skill_type skill,
	                t_stationary_adventure_object* altar);

protected:
	virtual ~t_dialog_altar();

private:
	char m_unknown_cc[0x30];
};

#endif
