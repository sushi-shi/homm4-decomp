#include "precompiled.h"

#include "stoning_animation.h"

#include "battlefield.h"
#include "combat_creature.h"
#include "combat_sounds.h"
#include "format_string.h"
#include "options.h"
#include "sound.h"
#include "sound_configurations.h"
#include "va.h"

VA(0x00878d90, 0x100)
t_stoning_animation::t_stoning_animation(t_combat_creature& creature, int count)
	: t_counted_idle_processor(10000 / get_combat_animation_speed()), t_counted_animation(creature.get_battlefield()),
	  m_creature(creature)
{
	m_count = count;
	m_battlefield.add_text(creature, format_string("-%i", count), creature.get_message_color(), k_message_icon_stoned);
}

VA(0x00878f20, 0x176)
void t_stoning_animation::on_idle()
{
	int saturation = m_creature.get_saturation();

	if (saturation == 0)
	{
		t_counted_ptr<t_stoning_animation> self(this); // the creature lets it go

		m_creature.kill(m_count);
		suspend_idle_processing();
		animation_ended();
		if (m_creature.get_number() > 0)
		{
			m_creature.set_saturation(k_normal_saturation);
			m_battlefield.invalidate(m_creature);
			m_creature.set_wait_animation();
			m_battlefield.update_state();
			return;
		}
		if (!m_creature.is_summoned() || m_creature.can_use_rebirth())
		{
			m_creature.set_color(0, 0, k_normal_saturation, k_normal_brightness);
			m_battlefield.invalidate(m_creature);
			m_creature.animate_death(true, get_action_message());
			return;
		}
		m_creature.animate_death(false, get_action_message());
		return;
	}
	saturation -= 16;
	if (saturation <= 0)
	{
		set_delay(40000 / get_combat_animation_speed()); // the gray creature stays for a while
		saturation = 0;
	}
	m_creature.set_saturation(saturation);
	m_battlefield.invalidate(m_creature);
}

VA(0x008790a0, 0x141)
t_freeze_animation::t_freeze_animation(t_combat_creature& creature)
	: t_counted_idle_processor(10000 / get_combat_animation_speed()), t_counted_animation(creature.get_battlefield()),
	  m_creature(creature)
{
	get_combat_sound(k_spell_frozen)->play(get_sound_volume());
}

// Evidence: the debug build has five constants in this function. Four are the values of the frozen
// colour; that the fifth is the number of steps is our reading: 244 / 16 and 400 / 16 are the
// steps of the game, 15 and 25.
VA(0x00879280, 0x12c)
void t_freeze_animation::on_idle()
{
	int       hue_delta = m_creature.get_hue_delta();
	int       brightness = m_creature.get_brightness();
	int       saturation = m_creature.get_saturation();
	int const k_frozen_hue = 430;
	int const k_frozen_hue_delta = 256;
	int const k_frozen_saturation = 400;
	int const k_frozen_brightness = 500; // in parts of k_normal_brightness
	int const k_step_count = 16;

	if (hue_delta == k_frozen_hue_delta && saturation == k_frozen_saturation)
	{
		t_counted_ptr<t_freeze_animation> self(this); // the creature lets it go

		suspend_idle_processing();
		animation_ended();
		m_creature.set_wait_animation();
		m_battlefield.update_state();
		return;
	}
	if (hue_delta == 0)
	{
		saturation = 0;
		brightness = k_normal_brightness;
	}
	brightness += (k_frozen_brightness - k_normal_brightness) / k_step_count;
	if (brightness > k_frozen_brightness)
		brightness = k_frozen_brightness;
	saturation += k_frozen_saturation / k_step_count;
	if (saturation >= k_frozen_saturation)
	{
		set_delay(40000 / get_combat_animation_speed()); // the blue creature stays for a while
		saturation = k_frozen_saturation;
		brightness = k_frozen_brightness;
	}
	m_creature.set_color(k_frozen_hue, k_frozen_hue_delta, saturation, brightness);
	m_battlefield.invalidate(m_creature);
}
