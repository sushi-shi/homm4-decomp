// The pictures of a spell over a creature.
#ifndef SPELL_EFFECT_WINDOW_H
#define SPELL_EFFECT_WINDOW_H

#include "animated_window.h"
#include "counted_animation.h"
#include "counted_ptr.h"
#include "spell.h"

class t_combat_creature;

class t_spell_effect_window : public t_animated_window, public t_counted_animation
{
public:
	t_spell_effect_window(t_combat_creature* creature, t_cached_ptr<t_animation> const& animation, t_screen_point point,
	                      int speed, t_window* parent);

	virtual void on_animation_end();

protected:
	t_counted_ptr<t_combat_creature> m_creature;
}; // SIZE(t_spell_effect_window, 0x14c)

// The animation of a spell without pictures of its own is that of misfortune.
t_cached_ptr<t_animation> get_spell_animation(t_spell spell, double scale);

#endif
