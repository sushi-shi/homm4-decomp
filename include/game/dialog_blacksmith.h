// Where the heroes of an army buy artifacts from a smith or in a conservatory.
//
// Evidence: only what the smith on the adventure map uses is described; the size is that of operator new in its
// activate_trigger.
#ifndef DIALOG_BLACKSMITH_H
#define DIALOG_BLACKSMITH_H

#include <string>

#include "window.h"

class t_army;
class t_artifact;

class t_dialog_blacksmith : public t_window
{
public:
	t_dialog_blacksmith(t_window* parent);

	int init_dialog(t_window* parent, t_army* army, t_artifact* items_1, t_artifact* items_2, t_artifact* items_3,
	                std::string const& title);

private:
	char m_unknown[0x5d0 - sizeof(t_window)];
};

#endif
