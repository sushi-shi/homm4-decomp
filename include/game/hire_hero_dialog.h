// Lets the player hire a hero, in a tavern or in a town.
//
// Evidence: only what the tavern needs is described; the debug map has the names.
#ifndef HIRE_HERO_DIALOG_H
#define HIRE_HERO_DIALOG_H

#include "default_heroes.h"
#include "window.h"

class t_adventure_frame;
class t_adventure_map;

class t_hire_hero_dialog : public t_window
{
public:
	t_hire_hero_dialog(int const* costs, int gold, t_adventure_map const& map, t_window* parent, t_adventure_frame* frame);

	t_default_hero const& get_data() const // the hero that the player chose
	{
		return m_data;
	}

private:
	char           m_unknown_c4[0x4c];
	t_default_hero m_data;
	char           m_unknown_160[0x208];
};

#endif
