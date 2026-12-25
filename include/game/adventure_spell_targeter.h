// Waits for the player to choose the target of a spell on the adventure map.
//
// Evidence: the function table 0x00979e0c, and that of the only class that is
// derived from it (0x00979dfc).
#ifndef ADVENTURE_SPELL_TARGETER_H
#define ADVENTURE_SPELL_TARGETER_H

#include "counted_object.h"

class t_adventure_map_window;
struct t_screen_point;

class t_adventure_spell_targeter : public t_counted_object
{
public:
	virtual void cast_spell(t_adventure_map_window& window, t_screen_point const& point) = 0;
	virtual bool is_valid_target(t_adventure_map_window const& window, t_screen_point const& point) = 0;
}; // SIZE(t_adventure_spell_targeter, 0x8)

#endif
