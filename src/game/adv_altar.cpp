#include "precompiled.h"

#include "adv_altar.h"

#include <assert.h>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "dialog_altar.h"
#include "enum_operators.h"
#include "hero.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "simple_dialog.h"
#include "skill_properties.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_bitset.h"
#include "streambuf_operators.h"

namespace
{
	int const k_random_map_version = 1;

	DATA_AT(0x00971d48)
	char const* const k_model_names[k_primary_skill_count] = {
		"Scholars.Tactician",
		"Scholars.Combat",
		"Scholars.Scout",
		"Scholars.Noble",
		"Scholars.Priest",
		"Scholars.Scholar",
		"Scholars.Lich",
		"Scholars.Sorcerer",
		"Scholars.Druid",
	};
	float const       k_base_value = 100.0f;

	t_register_with_type<t_adv_altar>     k_registration(k_adv_object_teacher);
	t_object_registration<t_random_altar> k_random_registration(k_adv_object_random_teacher);
}

VA(0x0042d470, 0x5e)
t_skill_type hero_can_learn_more_skill(t_skill_type primary_skill, t_hero const* hero)
{
	for (t_skill_type skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
	{
		t_skill_type primary = get_primary_skill(skill);

		if (primary != primary_skill)
			continue;

		t_skill_mastery mastery = hero->get_skill(skill);

		if (mastery == k_mastery_grandmaster)
			continue;
		if (hero->can_learn(t_skill(skill, enum_add(mastery, 1))))
			return skill;
	}
	return k_skill_none;
}

VA(0x0042d4d0, 0x11b)
t_adv_altar::t_adv_altar(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_stationary_adventure_object(model_name)
{
	m_skill = static_cast<t_skill_type>(type.major_subtype());
}

VA(0x0042d680, 0x1a6)
t_adv_altar::t_adv_altar(t_skill_type skill)
	: t_stationary_adventure_object(k_model_names[skill]), m_skill(skill)
{
	assert(get_major_subtype() == skill);
}

VA(0x0042d830, 0x6f7)
void t_adv_altar::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                   t_adventure_frame* frame)
{
	assert(army != NULL);

	t_player* player = army->get_owner();

	if (player == NULL)
		return;
	if (player->is_computer())
	{
		select_skill_for_computer(*army);
		return;
	}

	t_creature_array&    creatures = army->get_creatures();
	std::vector<t_hero*> heroes;
	bool                 has_heroes = false;
	bool                 is_denied = false;
	bool                 are_dead = true;
	// Chosen for the match, not proven: the debug build has a constructor here that nothing
	// reads; the name is ours.
	t_screen_point       position;
	t_skill_type         skill = m_skill;
	std::vector<t_hero*> denied_heroes; // Dead in retail (never used): the game builds and frees a second vector
	int                  i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = creatures[i].get_hero();

		if (hero == NULL)
			continue;
		has_heroes = true;
		if (hero->is_dead())
			continue;
		are_dead = false;
		if (hero->get_skill(skill) == k_mastery_none)
		{
			if (hero->get_primary_skill_count() >= k_primary_skill_limit)
			{
				is_denied = true;
				continue;
			}
		}
		else if (hero_can_learn_more_skill(skill, hero) == k_skill_none)
		{
			is_denied = true;
			continue;
		}
		heroes.push_back(hero);
	}

	std::string text;

	if (!has_heroes)
	{
		text = get_text("no_heroes");
		if (yes_no_dialog(text, get_dialog_bottom(point), false))
			destroy();
		return;
	}
	if (heroes.size() == 0)
	{
		if (are_dead)
			text = get_text("dead_heroes");
		else if (is_denied == true)
			text = get_text("denied");
		else
			text = get_text("no_heroes"); // Dead in retail (never reached)
		if (yes_no_dialog(text, get_dialog_bottom(point), false))
			destroy();
		return;
	}

	t_counted_ptr<t_dialog_altar> dialog;

	dialog = new t_dialog_altar(frame);
	dialog->init_dialog(heroes, army->get_owner(), m_skill, this);

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_university)->play(get_sound_volume());
	if (dialog->run_modal())
		destroy();
	play_music(music);
}

// The altar is gone afterwards even if no hero could learn anything.
VA(0x0042df30, 0x1ee)
void t_adv_altar::select_skill_for_computer(t_army& army)
{
	t_skill_type best_skill = k_skill_none;
	float        best_value = 0.0f;
	t_hero*      best_hero = NULL;
	int          i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = army[i].get_hero();

		if (hero == NULL || hero->is_dead())
			continue;

		t_skill_mastery mastery = hero->get_skill(m_skill);

		if (mastery == k_mastery_none)
		{
			if (!ai_wants_primary_skill(hero, m_skill, &army) || hero->get_primary_skill_count() >= k_primary_skill_limit)
				continue;

			t_skill skill(m_skill, enum_add(mastery, 1));
			float   value = ai_value_of_skill_increase(hero, skill, &army, true) + k_base_value;

			if (value > best_value)
			{
				best_value = value;
				best_hero = hero;
				best_skill = m_skill;
			}
		}
		else
		{
			t_skill_type type = hero_can_learn_more_skill(m_skill, hero);

			if (type != k_skill_none)
			{
				t_skill skill(type, enum_add(hero->get_skill(type), 1));
				float   value = ai_value_of_skill_increase(hero, skill, &army, true) + k_base_value;

				if (value > best_value)
				{
					best_value = value;
					best_hero = hero;
					best_skill = type;
				}
			}
		}
	}
	if (best_hero != NULL)
	{
		best_hero->learn_skill(t_skill(best_skill, enum_add(best_hero->get_skill(best_skill), 1)));
		best_hero->update_class();
	}
	else
		assert(false); // Chosen for the match: the debug build has an assertion here, its words are ours.

	// Chosen for the match, not proven: the debug build has 7 bytes here that nothing
	// reads; the name is ours.
	int count = 0;

	destroy();
}

// Evidence: folded with t_adv_magic_gem::read.
bool t_adv_altar::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_skill = static_cast<t_skill_type>(get<int>(stream));
	return true;
}

VA(0x0042e120, 0x3f)
bool t_adv_altar::write(std::streambuf& stream) const
{
	put<int>(stream, m_skill);
	return true;
}

VA(0x0042e160, 0x143)
float t_adv_altar::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	float best_value = 0.0f;
	int   i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_hero();

		if (hero == NULL || hero->is_dead())
			continue;

		t_skill_mastery mastery = hero->get_skill(m_skill);

		if (mastery == k_mastery_none)
		{
			if (ai_wants_primary_skill(hero, m_skill, &army) && hero->get_primary_skill_count() < k_primary_skill_limit)
			{
				t_skill skill(m_skill, enum_add(mastery, 1));
				float   value = ai_value_of_skill_increase(hero, skill, &army, true) + k_base_value;

				if (value > best_value)
					best_value = value;
			}
		}
		else
		{
			t_skill_type type = hero_can_learn_more_skill(m_skill, hero);

			if (type != k_skill_none)
			{
				t_skill skill(type, enum_add(hero->get_skill(type), 1));
				float   value = ai_value_of_skill_increase(hero, skill, &army, true) + k_base_value;

				if (value > best_value)
					best_value = value;
			}
		}
	}
	return best_value;
}

VA(0x0042e2b0, 0x131)
t_random_altar::t_random_altar(std::string const& model_name)
	: t_stationary_adventure_object(model_name), m_skills(~std::bitset<k_primary_skill_count>()), m_linkage_data(true), m_skill(k_skill_life)
{
}

VA(0x0042e4b0, 0x105)
bool t_random_altar::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_random_map_version)
		return false;
	if (version > 0)
	{
		m_skills = get_bitset<k_primary_skill_count>(stream);
		if (!m_linkage_data.read_from_map(stream))
			return false;
	}
	else
	{
		m_skills = ~std::bitset<k_primary_skill_count>();
		m_linkage_data.reset();
	}
	return true;
}

// Draws the skill that the altar teaches. A link to a player or a town narrows the draw to the
// school of magic of that alignment, or for Might to the four skills that are no magic; of
// these the game takes the ones that the map allows. If none is left it draws among all that
// the map allows. A link to a town is answered only from the second pass on: true means that
// the altar has to wait for it.
VA(0x0042e5c0, 0x240)
bool t_random_altar::preplacement(t_adventure_map& map, int pass)
{
	if (t_stationary_adventure_object::preplacement(map, pass))
		return true;

	std::bitset<k_primary_skill_count> skills;

	switch (m_linkage_data.get_link_alignment(map, pass))
	{
		case t_linkage_data::k_link_life:
			skills[k_skill_life] = true;
			break;
		case t_linkage_data::k_link_order:
			skills[k_skill_order] = true;
			break;
		case t_linkage_data::k_link_death:
			skills[k_skill_death] = true;
			break;
		case t_linkage_data::k_link_chaos:
			skills[k_skill_chaos] = true;
			break;
		case t_linkage_data::k_link_nature:
			skills[k_skill_nature] = true;
			break;
		case t_linkage_data::k_link_might:
			skills[k_skill_tactics] = true;
			skills[k_skill_toughness] = true;
			skills[k_skill_scouting] = true;
			skills[k_skill_nobility] = true;
			break;
		case t_linkage_data::k_link_random:
			skills = ~std::bitset<k_primary_skill_count>();
			break;
		case t_linkage_data::k_link_not_ready:
			return true;
		default:
			assert(false);
			skills = ~std::bitset<k_primary_skill_count>();
			break;
	}

	std::bitset<k_primary_skill_count> choices = skills & m_skills;

	if (choices.none())
	{
		choices = m_skills;
		if (choices.none())
			choices = skills;
	}

	int count = random(choices.count());

	m_skill = k_skill_tactics;
	while (!choices[m_skill])
		enum_incr(m_skill);
	while (count != 0)
	{
		enum_incr(m_skill);
		while (!choices[m_skill])
			enum_incr(m_skill);
		count--;
	}
	return false;
}

VA(0x0042e800, 0x6f)
void t_random_altar::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_adv_altar* altar = new t_adv_altar(m_skill);

	altar->place(map, point);
}
