// What the dialogs of armies, of the armies of a town and of those of a garrison have in common.
//
// Evidence: partial, only the size.
#ifndef ARMY_DIALOG_BASE_H
#define ARMY_DIALOG_BASE_H

#include "window.h"

class t_army_dialog_base : public t_window
{
public:
	virtual ~t_army_dialog_base();

private:
	char m_unknown_c4[0x244];
};

#endif
