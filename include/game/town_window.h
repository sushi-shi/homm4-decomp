// The screen of a town.
//
// Evidence: only what the dialogs of a town use is described; the place of the frame comes from their constructors.
#ifndef TOWN_WINDOW_H
#define TOWN_WINDOW_H

#include "window.h"

class t_adventure_frame;

class t_town_window : public t_window
{
public:
	t_adventure_frame* get_adventure_frame() const
	{
		return m_adventure_frame;
	}

private:
	char               m_unknown_c4[8];
	t_adventure_frame* m_adventure_frame;
};

#endif
