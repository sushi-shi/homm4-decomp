// The pictures of a spell over a creature.
//
// Evidence: partial, only what t_combat_creature needs.
#ifndef SPELL_EFFECT_WINDOW_H
#define SPELL_EFFECT_WINDOW_H

#include "animated_window.h"
#include "spell.h"

class t_spell_effect_window : public t_animated_window
{
protected:
	virtual void on_animation_end();
};

t_cached_ptr<t_animation> get_spell_animation(t_spell spell, double scale);

#endif
