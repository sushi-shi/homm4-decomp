#include "precompiled.h"

#include "adv_fountain.h"

#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "basic_dialog.h"
#include "hero.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "sound.h"
#include "sound_configurations.h"
#include "va.h"

namespace
{
	// The subtypes of the object. Two more, the fountains of fortune and of
	// youth, are in luck_object.cpp.
	//
	// Evidence: the names are those of the subtypes in adv_object_type.cpp.
	enum t_fountain_type
	{
		k_fountain_of_strength,
		k_spring_of_speed,
		k_fountain_of_vigor,
		k_pool_of_power
	};

	DATA(0x00a8f018)
	t_object_registration<t_adv_fountain> const k_registration(k_adv_object_fountain);

	// Retail bug: here, below and in the dialog the two spells count as 20 percent more. They give
	// 25, see t_hero::get_hit_points and get_damage_low.
	float ai_additional_hit_point_value(t_hero const* hero)
	{
		int amount = hero->get_hit_points() * 0.2f;

		if (amount < 12)
			amount = 12;
		return ai_value_of_additional_hit_points(hero, amount);
	}

	// Retail bug: 1 and 0 were meant as "shooter" and "not", but get_damage_low takes the level. So
	// every hero counts with the damage of the first level, and always as a shooter.
	float ai_additional_damage_value(t_hero const* hero)
	{
		float ranged = hero->get_damage_low(1) * 0.2;
		float melee = hero->get_damage_low(0) * 0.2;
		float low;
		float high;

		if (ranged > melee)
		{
			low = ranged;
			high = hero->get_damage_high(1) * 0.2;
			return ai_value_of_additional_damage(hero, true, low, high);
		}
		low = melee;
		high = hero->get_damage_high(0) * 0.2;
		return ai_value_of_additional_damage(hero, false, low, high);
	}
}

VA(0x004417a0, 0x111)
t_adv_fountain::t_adv_fountain(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

// Retail bug: the spell is meant to last until the next combat, but only a combat that is played
// ends it (t_combat_creature::transfer_spells). After a quick combat the hero keeps it, though the
// bonus of a temple is taken away there.
//
// Retail bug: only the last hero decides whether the text says that nobody got anything.
//
// Retail bug: the dialog shows 20 percent more damage or hit points and 2 points of speed. The
// spells give 25 percent and 3 points.
VA(0x00441950, 0x6ac)
void t_adv_fountain::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                      t_adventure_frame* frame)
{
	std::vector<t_hero*>          heroes; // Dead in retail (never used)
	bool                          has_heroes = false;
	bool                          is_new = false;
	bool                          has_icons = false;
	int                           type = get_type().major_subtype();
	t_creature_array&             creatures = army->get_creatures();
	t_counted_ptr<t_basic_dialog> dialog;
	int                           i;

	dialog = new t_basic_dialog(0);
	dialog->set_title(get_name());
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = creatures[i].get_hero();

		if (hero == 0 || hero->is_dead())
			continue;
		has_heroes = true;
		switch (type)
		{
		case k_fountain_of_strength:
			is_new = !hero->is_spell_active(k_spell_strength);
			hero->set_spell(k_spell_strength, true);
			if (is_new && !has_icons)
			{
				dialog->add_damage(20, 20, true);
				has_icons = true;
			}
			break;
		case k_spring_of_speed:
			is_new = !hero->is_spell_active(k_spell_speed);
			hero->set_spell(k_spell_speed, true);
			if (is_new && !has_icons)
			{
				dialog->add_speed(2);
				has_icons = true;
			}
			break;
		case k_fountain_of_vigor:
			is_new = !hero->is_spell_active(k_spell_health_boost);
			hero->set_spell(k_spell_health_boost, true);
			if (is_new && !has_icons)
			{
				dialog->add_hit_points(20, true);
				has_icons = true;
			}
			break;
		case k_pool_of_power:
			is_new = !hero->is_spell_active(k_spell_strength) || !hero->is_spell_active(k_spell_health_boost);
			hero->set_spell(k_spell_strength, true);
			hero->set_spell(k_spell_health_boost, true);
			if (is_new && !has_icons)
			{
				dialog->add_damage(20, 20, true);
				dialog->add_hit_points(20, true);
				has_icons = true;
			}
			break;
		}
	}
	if (army->get_owner()->is_computer())
		return;

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_mana)->play(get_sound_volume());

	std::string text;

	text = get_text("initial");
	if (!has_heroes)
		text = get_text("no_heroes");
	else if (!is_new)
		text = get_text("empty");
	dialog->set_text(text);
	dialog->add_ok_button();
	dialog->open(get_dialog_bottom(point));
	dialog->run_modal();
	play_music(music);
}

VA(0x00442000, 0x2a8)
float t_adv_fountain::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	int   type = get_type().major_subtype();
	float result = 0.0f;
	int   i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = army[i];
		t_hero const*           hero = stack.get_const_hero();

		if (hero == 0)
			continue;
		switch (type)
		{
		case k_fountain_of_strength:
			if (!hero->is_spell_active(k_spell_strength))
				result += ai_additional_damage_value(hero);
			break;
		case k_spring_of_speed:
			if (!hero->is_spell_active(k_spell_speed))
				result += ai_value_of_additional_speed(hero, 2);
			break;
		case k_fountain_of_vigor:
			if (!hero->is_spell_active(k_spell_health_boost))
				result += ai_additional_hit_point_value(hero);
			break;
		case k_pool_of_power:
			if (!hero->is_spell_active(k_spell_strength))
				result += ai_additional_damage_value(hero);
			if (!hero->is_spell_active(k_spell_health_boost))
				result += ai_additional_hit_point_value(hero);
			break;
		default:
			assert(false);
		}
	}
	return result;
}
