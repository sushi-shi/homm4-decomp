#include "precompiled.h"

#include "adv_coliseum.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "combat_context_coliseum.h"
#include "creature_traits.h"
#include "dialog_coliseum.h"
#include "expansion_version.h"
#include "external_string.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "hero_portrait.h"
#include "installed_expansion.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random_monster_experience.h"
#include "run_combat.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"

DATA_AT(0x00a8ef58)
extern t_external_string const k_text_gathering_storm_required_error("gathering_storm_required_error");

namespace
{
	// The subtypes of the object, by their keywords in adv_object_type.cpp.
	enum t_coliseum_type
	{
		k_coliseum_of_might,
		k_coliseum_of_magic
	};

	DATA_AT(0x00a8ef54)
	t_object_registration<t_adv_coliseum> const k_registration(k_adv_object_coliseum);
}

VA(0x0043a660, 0x1ca)
t_adv_coliseum::t_adv_coliseum(std::string const& model_name)
	: t_single_use_object(model_name)
{
	if (get_installed_expansion() < k_gathering_storm)
	{
		ok_dialog(k_text_gathering_storm_required_error);
		throw t_adventure_map::t_read_failure_no_message();
	}
}

VA(0x0043a860, 0x99)
t_adv_coliseum::~t_adv_coliseum()
{
}

// One hero may fight. The player chooses among those who have not been here and can still learn
// something; the computer sends the one of the highest level.
VA(0x0043a900, 0xc83)
void t_adv_coliseum::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                      t_adventure_frame* frame)
{
	std::vector<t_coliseum_hero>        heroes;
	bool                                no_heroes = true;
	bool                                none_can_add_experience = true;
	bool                                all_dead = true;
	bool                                all_visited = true;
	t_creature_array*                   creatures = army;
	t_player*                           owner = army->get_owner();
	std::vector<t_counted_ptr<t_hero> > ineligible_heroes;
	int                                 i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = (*creatures)[i].get_hero();

		if (hero == NULL)
			continue;
		no_heroes = false;
		if (hero->is_dead())
			continue;
		all_dead = false;

		t_coliseum_hero entry;

		entry.hero = hero;

		t_hero_keyword_replacer replacer;

		replacer.add_hero(hero);
		if (!hero->can_add_experience(owner))
		{
			entry.can_fight = false;
			entry.help_text = replacer(get_text("rejected.cant_add_experience"));
			ineligible_heroes.push_back(hero);
		}
		else
		{
			none_can_add_experience = false;
			if (hero->has_visited(*this))
			{
				entry.can_fight = false;
				entry.help_text = replacer(get_text("rejected.visited"));
			}
			else
			{
				entry.can_fight = true;
				all_visited = false;
				entry.help_text = hero->get_name(false);
			}
		}
		heroes.push_back(entry);
	}

	if (no_heroes || all_dead || none_can_add_experience || all_visited)
	{
		if (owner != NULL && !owner->is_computer())
		{
			std::string text;

			if (no_heroes)
				text = get_text("no hero");
			else if (all_dead)
				text = get_text("dead_heroes");
			else if (none_can_add_experience)
			{
				t_hero_keyword_replacer                       replacer;
				std::vector<t_counted_ptr<t_hero> >::iterator hero;

				for (hero = ineligible_heroes.begin(); hero != ineligible_heroes.end(); ++hero)
					replacer.add_hero(hero->get());
				if (ineligible_heroes.size() == 1)
					text = replacer(get_text("cant_add_experience_singular"));
				else
					text = replacer(get_text("cant_add_experience_plural"));
			}
			else
				text = get_text("visited");
			ok_dialog(text, get_dialog_bottom(point));
		}
	}
	else
	{
		t_hero* selected_hero = NULL;

		if (owner != NULL && !owner->is_computer())
		{
			t_sound_cache music(get_music_playing());

			stop_music();
			get_dialog_sound(k_dialog_sound_combat_start)->play(get_sound_volume());

			t_counted_ptr<t_dialog_coliseum> dialog(new t_dialog_coliseum(frame, this, heroes));

			if (dialog->run_modal())
				selected_hero = dialog->get_hero();
			else
				play_music(music);
		}
		else
		{
			int j;

			for (j = 0; j < heroes.size(); j++)
			{
				if (!heroes[j].can_fight)
					continue;
				if (selected_hero == NULL || heroes[j].hero->get_level() > selected_hero->get_level())
					selected_hero = heroes[j].hero;
			}
		}
		if (selected_hero != NULL)
		{
			t_counted_ptr<t_combat_context_coliseum> context(new t_combat_context_coliseum(army, selected_hero, this));

			run_combat(*context, false, false);
		}
	}
}

// Evidence: folded with the ordinary functions at 0x0040f610, so this one is no inline function.
// The Mac version has an empty function at this place (0x60c380).
void t_adv_coliseum::visit(t_hero* hero)
{
}

VA(0x0043b590, 0xf7)
t_counted_ptr<t_creature> t_adv_coliseum::get_opponent(t_creature_stack const& hero, bool is_human) const
{
	t_creature_type type = get_major_subtype() == k_coliseum_of_might ? k_creature_black_dragon : k_creature_faerie_dragon;
	double          experience = hero.get_experience_value(k_whole_stack);
	double          count = experience / get_traits(type).experience;

	if (is_human)
		count *= get_monster_difficulty(get_map()->get_player_difficulty());

	int number = static_cast<int>(count + 0.5);

	if (number < 1)
		number = 1;
	return new t_creature(type, number);
}
