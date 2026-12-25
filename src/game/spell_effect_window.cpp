#include "precompiled.h"

#include "spell_effect_window.h"

#include "battlefield.h"
#include "combat_creature.h"
#include "enum_operators.h"
#include "scaled_animation_cache.h"
#include "spell_properties.h"

namespace
{
	// The animations of all spells in one size.
	class t_spell_effect_cache
	{
	public:
		t_spell_effect_cache(double scale);

		t_cached_ptr<t_animation> get_effect(t_spell spell) const;
		double                    get_scale() const
		{
			return m_scale;
		}

	private:
		t_animation_cache m_effects[k_spell_effect_count];
		double            m_scale;
	};
}

t_spell_effect_cache::t_spell_effect_cache(double scale)
{
	m_scale = scale;

	std::string name;

	for (t_spell spell = t_spell(0); spell < k_spell_effect_count; enum_incr(spell))
	{
		name = "spell.";
		name += get_spell_keyword(spell);
		m_effects[spell] = t_scaled_animation_cache(name, scale);
	}
}

t_cached_ptr<t_animation> t_spell_effect_cache::get_effect(t_spell spell) const
{
	t_cached_ptr<t_animation> result = m_effects[spell].get();

	if (result == 0)
		result = m_effects[k_spell_misfortune].get();
	return result;
}

t_spell_effect_window::t_spell_effect_window(t_combat_creature* creature, t_cached_ptr<t_animation> const& animation,
                                             t_screen_point point, int speed, t_window* parent)
	: t_animated_window(animation, point, speed, parent), t_counted_animation(creature->get_battlefield())
{
	m_creature = creature;
}

void t_spell_effect_window::on_animation_end()
{
	m_creature->set_spell_animation(0);
	m_creature = 0;
	close();
	animation_ended();
}

t_cached_ptr<t_animation> get_spell_animation(t_spell spell, double scale)
{
	static std::vector<t_spell_effect_cache> caches;

	int i;

	for (i = 0; i < caches.size(); i++)
	{
		if (caches[i].get_scale() == scale)
			break;
	}
	if (i == caches.size())
		caches.push_back(t_spell_effect_cache(scale));
	return caches[i].get_effect(spell);
}
