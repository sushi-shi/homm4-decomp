// A window with a creature that stands on its terrain and moves, as it looks in combat.
//
// Evidence: partial, only the size and the constructor that other units use.
#ifndef COMBAT_MODEL_WINDOW_H
#define COMBAT_MODEL_WINDOW_H

#include "creature_type.h"
#include "screen_rect.h"
#include "town_type.h"
#include "window.h"

class t_hero;

class t_combat_model_window : public t_window
{
public:
	t_combat_model_window(t_screen_rect const& rect, t_window* parent); // empty
	t_combat_model_window(t_screen_rect const& rect, t_window* parent, t_creature_type type);
	t_combat_model_window(t_screen_rect const& rect, t_window* parent, t_hero const& hero);
	virtual ~t_combat_model_window();

	void set(t_creature_type type);
	void set(t_town_type town_type); // the terrain

private:
	unsigned char m_unknown_c4[0x34];
};

#endif
