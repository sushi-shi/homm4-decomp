// The window of a town.
//
// Evidence: partial, only what the dialogs of the town use. The functions are not written yet.
#ifndef TOWN_WINDOW_H
#define TOWN_WINDOW_H

#include "adventure_frame_listener.h"
#include "counted_ptr.h"
#include "creature_type.h"
#include "window.h"

class t_adventure_frame;
class t_army;
class t_external_string;
class t_town;
class t_external_string;
class t_town;

extern t_external_string const k_buy_building_not_owner;
extern t_external_string const k_buy_creatures_not_owner;

bool check_garrison_space(t_town* town, t_creature_type creature); // tells the player if there is none

extern t_external_string const k_buy_building_not_owner;
extern t_external_string const k_buy_creatures_not_owner;

bool check_garrison_space(t_town* town, t_creature_type creature); // tells the player if there is none

extern t_external_string const k_buy_building_not_owner;
extern t_external_string const k_buy_creatures_not_owner;

bool check_garrison_space(t_town* town, t_creature_type creature); // tells the player if there is none

class t_town_window : public t_window, public t_adventure_frame_listener
{
public:
	t_town_window(t_town* town, t_army* army, t_adventure_frame* frame);

	t_adventure_frame* get_adventure_frame() const
	{
		return m_adventure_frame;
	}
	t_counted_ptr<t_army> get_trading_army(t_town* town); // the visiting one
	void                  set_trading_army(t_town* town, t_counted_ptr<t_army> army);
	void                  trigger_temporary_army_events(); // of the armies that have left the town
	void                  update_materials();

protected:
	t_adventure_frame* m_adventure_frame;
	unsigned char      m_unknown_d0[0x620];
};

#endif
