#include "precompiled.h"

#include "adventure_events_spells_effect.h"

#include "adventure_map.h"
#include "adventure_object_global_id.h"
#include "adventure_spell_effect.h"
#include "army.h"
#include "combat_sounds.h"
#include "counted_ptr.h"
#include "game_time.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "va.h"

#include <assert.h>

namespace
{
	void play_sound(t_spell spell)
	{
		assert(spell >= 0 && spell < k_spell_count);

		t_cached_ptr<t_sound> sound = get_combat_sound(spell);

		if (sound.get() != 0)
			sound->play(get_sound_volume(), false, false);
	}
}

VA(0x0049ceb0, 0x26)
t_adventure_event_spells_effect::t_adventure_event_spells_effect()
	: t_adventure_event_base(k_adventure_event_spells_effect)
{
	m_army_id = 0;
	m_effect = k_spell_effect_none;
	m_run_modal = false;
}

VA(0x0049cf50, 0x3e)
t_adventure_event_spells_effect::t_adventure_event_spells_effect(unsigned int army_id, k_spell_effects_event_id effect,
                                                                 bool run_modal)
	: t_adventure_event_base(k_adventure_event_spells_effect)
{
	m_army_id = army_id;
	m_effect = effect;
	m_run_modal = run_modal;
	assert(m_army_id != 0 && m_effect != k_spell_effect_none);
	if (m_army_id == 0 || m_effect == k_spell_effect_none)
		m_is_valid = false;
}

VA(0x0049cf90, 0x273)
void t_adventure_event_spells_effect::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_army_id);

	if (object == 0)
		return;

	t_army* army = dynamic_cast<t_army*>(object);

	if (army == 0)
		return;

	switch (m_effect)
	{
		case k_spell_effect_magic_resistance:
		{
			t_counted_ptr<t_adv_magic_resistance_effect> effect = new t_adv_magic_resistance_effect(*army);

			play_sound(k_spell_magic_resistance);
			if (m_run_modal == true)
				effect->run_modal();
			break;
		}

		case k_spell_effect_mire:
		{
			t_counted_ptr<t_adv_mire_effect> effect = new t_adv_mire_effect(*army);

			play_sound(k_spell_mire);
			if (m_run_modal == true)
				effect->run_modal();
			break;
		}

		default:
			m_run_modal = false;
			break;
	}
	m_end_time = get_time();
}

void t_adventure_event_spells_effect::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
}

VA(0x0049d210, 0x90)
bool t_adventure_event_spells_effect::read(std::streambuf& stream, int version)
{
	m_army_id = read_adventure_global_id(stream);
	m_effect = static_cast<k_spell_effects_event_id>(get<int>(stream));
	m_run_modal = get<bool>(stream);
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049d2a0, 0x7c)
bool t_adventure_event_spells_effect::write(std::streambuf& stream)
{
	write_adventure_global_id(stream, m_army_id);
	put(stream, m_effect);
	put(stream, m_run_modal);
	return t_adventure_event_base::write(stream);
}
