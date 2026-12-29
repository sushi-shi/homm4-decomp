#include "precompiled.h"

#include "combat_sounds.h"

#include <string>

#include "adv_actor_action.h"
#include "combat_actor_action.h"
#include "creature_ability.h"
#include "creature_type.h"
#include "enum_operators.h"
#include "hero.h"
#include "hero_class_properties.h"
#include "sound.h"
#include "sound_cache.h"
#include "spell_properties.h"

VA(0x00610c90, 0x2f1)
static t_cached_ptr<t_sound> get_sound(t_creature_type type, t_combat_actor_action_id action)
{
	DATA_AT(0x00aabdf8)
	static t_sound_cache creature_sounds[k_creature_count][k_combat_actor_action_count];
	DATA_AT(0x00aae2f9)
	static bool creature_sounds_are_set = false;

	if (!creature_sounds_are_set)
	{
		std::string name;

		for (t_creature_type i = k_creature_air_elemental; i < k_creature_count; enum_incr(i))
			for (t_combat_actor_action_id j = k_combat_actor_action_block; j < k_combat_actor_action_count; enum_incr(j))
			{
				name = get_keyword(i);
				name += ".";
				name += get_combat_actor_action_name(j);
				creature_sounds[i][j] = t_sound_cache(name);
			}
		creature_sounds_are_set = true;
	}

	t_cached_ptr<t_sound> result = creature_sounds[type][action].get();

	if (result == NULL && (action == k_combat_actor_action_melee_down || action == k_combat_actor_action_melee_up))
		return get_sound(type, k_combat_actor_action_melee);
	return result;
}

VA(0x00610fb0, 0x3a0)
static t_cached_ptr<t_sound> get_sound(t_town_type alignment, bool is_mage, bool is_archer, bool is_male,
                                       t_combat_actor_action_id action)
{
	DATA_AT(0x00aaabf0)
	static t_sound_cache hero_sounds[k_town_type_count][k_hero_model_count][2][k_combat_actor_action_count];
	DATA_AT(0x00aae2fa)
	static bool hero_sounds_are_set = false;

	t_town_type              i;
	t_hero_combat_model_type type;

	if (!hero_sounds_are_set)
	{
		std::string prefix;
		std::string name;

		for (i = k_town_life; i < k_town_type_count; enum_incr(i))
			for (type = k_hero_model_fighter; type < k_hero_model_count; enum_incr(type))
				for (int j = 0; j < 2; j++)
				{
					prefix = get_combat_type_keyword(i, type, j == 1);
					for (t_combat_actor_action_id k = k_combat_actor_action_block; k < k_combat_actor_action_count; enum_incr(k))
					{
						name = prefix;
						name += ".";
						name += get_combat_actor_action_name(k);
						hero_sounds[i][type][j][k] = t_sound_cache(name);
					}
				}
		hero_sounds_are_set = true;
	}

	if (is_mage && alignment != k_town_might)
		type = k_hero_model_mage;
	else if (is_archer)
		type = k_hero_model_archer;
	else
		type = k_hero_model_fighter;

	t_cached_ptr<t_sound> result = hero_sounds[alignment][type][is_male][action].get();

	if (result == NULL)
		result = get_sound(k_creature_mage, action);
	return result;
}

VA(0x00610c00, 0x85)
t_cached_ptr<t_sound> get_combat_sound(t_creature_stack const& stack, t_combat_actor_action_id action)
{
	t_hero const* hero = stack.get_hero();

	if (hero != NULL)
		return get_sound(hero->get_alignment(), hero->uses_spellcaster_model(), hero->has_ability(k_ability_ranged), hero->is_male(),
		                 action);
	return get_sound(stack.get_creature_type(), action);
}

// Combat has more actions than the adventure map, and numbers them otherwise.
//
// Retail bug: the actions without a case here give no action of combat. What the game then plays
// depends on the compiler: it takes the number of the action on the adventure map for one of
// combat, so that full_walk sounds like melee_down.
VA(0x00611370, 0x84)
t_cached_ptr<t_sound> get_combat_sound(t_creature_stack const& stack, t_adv_actor_action_id action)
{
	t_combat_actor_action_id combat_action;

	switch (action)
	{
	case k_adv_actor_action_wait:
		combat_action = k_combat_actor_action_wait;
		break;
	case k_adv_actor_action_fidget:
		combat_action = k_combat_actor_action_fidget;
		break;
	case k_adv_actor_action_prewalk:
		combat_action = k_combat_actor_action_prewalk;
		break;
	case k_adv_actor_action_walk:
		combat_action = k_combat_actor_action_walk;
		break;
	case k_adv_actor_action_postwalk:
		combat_action = k_combat_actor_action_postwalk;
		break;
	case k_adv_actor_action_attack:
		combat_action = k_combat_actor_action_melee;
		break;
	}
	return get_combat_sound(stack, combat_action);
}

VA(0x00611400, 0x251)
t_cached_ptr<t_sound> get_combat_sound(t_spell spell)
{
	DATA_AT(0x00aaa518)
	static t_sound_cache spell_sounds[k_spell_effect_count];
	DATA_AT(0x00aae2fb)
	static bool spell_sounds_are_set = false;

	if (!spell_sounds_are_set)
	{
		std::string name;

		for (t_spell i = k_spell_acid; i < k_spell_effect_count; enum_incr(i))
		{
			name = "spell.";
			name += get_spell_keyword(i);
			spell_sounds[i] = t_sound_cache(name);
		}
		spell_sounds_are_set = true;
	}

	t_cached_ptr<t_sound> result = spell_sounds[spell].get();

	if (result == NULL)
		result = spell_sounds[k_spell_curse].get();
	return result;
}
