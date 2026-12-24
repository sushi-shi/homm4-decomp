// The window of a town.
//
// Evidence: partial, only what the dialogs of the town use. The functions are not written yet.
#ifndef TOWN_WINDOW_H
#define TOWN_WINDOW_H

#include "adventure_frame_listener.h"
#include "window.h"

class t_adventure_frame;
class t_external_string;

extern t_external_string const k_buy_building_not_owner;

class t_town_window : public t_window, public t_adventure_frame_listener
{
public:
	t_adventure_frame* get_adventure_frame() const
	{
		return m_adventure_frame;
	}

protected:
	t_adventure_frame* m_adventure_frame;
};

#endif
