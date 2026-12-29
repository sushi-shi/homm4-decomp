#include "precompiled.h"

#include "magic_university.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "external_string.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "select_skill_from_set.h"
#include "seminary_window.h"
#include "simple_dialog.h"
#include "single_use_object.h"
#include "skill.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

#include <assert.h>

namespace
{
	int const k_price = 2000;
	int const k_magic_university_subtype = 0;
	int const k_war_college_subtype = 1;
	int const k_map_version = 1;
	int const k_version = 2;

	DATA_AT(0x00abe050)
	t_object_registration<t_magic_university> k_registration(k_adv_object_school, k_magic_university_subtype);
	DATA_AT(0x00abe04c)
	t_object_registration<t_war_college>      k_war_university_registration(k_adv_object_school, k_war_college_subtype);
}

VA(0x00765e40, 0x192)
t_magic_university::t_magic_university(t_stationary_adventure_object const& object)
	: t_stationary_adventure_object(object), m_allowed_skills(~t_skill_set())
{
}

// The computer buys at once: each of its heroes learns the skill that is worth most, then the next
// one, until no skill is worth its price. A human player gets a window.
//
// Retail bug: the dead heroes of the computer learn too.
VA(0x007660a0, 0x76a)
void t_magic_university::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                          t_adventure_frame* frame)
{
	std::vector<t_hero*> heroes;
	t_creature_array*    creatures = &army->get_creatures();
	std::string          name; // Dead in retail (never used)
	int const            price = k_price;
	t_hero*              hero;
	int                  i;
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	int                  count;

	if (army->get_owner_number() >= 0)
		m_visited_players[army->get_owner_number()] = true;
	else
		return;
	if (army->get_owner()->is_computer())
	{
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			t_hero* hero = (*army)[i].get_hero();

			if (hero == NULL)
				continue;

			t_skill_type skill = get_best_compatible_skill(hero, army);

			while (skill != k_skill_none)
			{
				hero->learn_skill(t_skill(skill, k_mastery_basic), NULL);
				army->get_owner()->spend(k_gold, price);
				skill = get_best_compatible_skill(hero, army);
			}
		}
		return;
	}

	bool are_dead = true;
	bool has_heroes = false;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		hero = (*creatures)[i].get_hero();

		if (hero == NULL)
			continue;
		has_heroes = true;
		if (hero->is_dead())
			continue;
		are_dead = false;
		heroes.push_back(hero);
	}

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_university)->play(get_sound_volume());

	std::string text;

	if (has_heroes && are_dead == true)
	{
		text = get_text("heroes_dead");
		if (text == "")
			text = k_text_dead_heroes_ineligible;
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}
	if (!has_heroes)
	{
		text = get_text("help.empty");
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}

	select_heroes_dialog(heroes, frame, army);
	play_music(music);
}

VA(0x00766810, 0x11)
t_skill_set const& t_magic_university::get_default_available_skill_set()
{
	return get_skill_set(false, true, true, false);
}

// Draws the four skills. Those that the author of the map prefers for this place come first,
// allowed or not. The others are allowed by the place and by the map; when these run out, the place
// alone decides, then the map alone, and at last its kind.
VA(0x00766830, 0x244)
void t_magic_university::set_available_skills()
{
	t_adventure_map* map = get_map();

	assert(map != NULL);

	t_skill_set      used_skills;
	t_skill_set      skills = m_allowed_skills & map->get_allowed_skills();
	t_skill_set      preferred_skills = m_preferred_skills;
	int              i;

	for (i = 0; i < k_skill_count; i++)
	{
		if (skills.none())
		{
			skills = m_allowed_skills & ~used_skills;
			if (skills.none())
			{
				skills = map->get_allowed_skills() & ~used_skills;
				if (skills.none())
					skills = get_default_available_skill_set() & ~used_skills;
			}
		}

		t_skill_type skill = select_skill_from_set(skills, preferred_skills);

		skills[skill] = false;
		preferred_skills[skill] = false;
		used_skills[skill] = true;
		m_skills.push_back(skill);
	}
}

// Retail bug: it gets the living heroes, but the window shows all heroes of the army. So a dead
// hero can learn if a living one is there.
void t_magic_university::select_heroes_dialog(std::vector<t_hero*> const& heroes, t_adventure_frame* frame,
                                              t_army* army)
{
	t_seminary_window* window = new t_seminary_window(army, NULL, *this, get_name(), m_skills, frame, frame);

	window->run_modal();
}

VA(0x00766a80, 0x246)
bool t_magic_university::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	int i;

	if (version < 1)
	{
		m_allowed_skills = get_default_available_skill_set();
		m_preferred_skills.reset();
		return true;
	}
	if (version < 2)
		int count = get<int>(stream); // Dead in retail (never read)
	for (i = 0; i < k_skill_count; i++)
		m_skills.push_back(static_cast<t_skill_type>(get<unsigned char>(stream)));
	return m_visited_players.read(stream);
}

VA(0x00766cd0, 0xab)
bool t_magic_university::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	if (version == 0)
	{
		m_allowed_skills = get_default_available_skill_set();
		m_preferred_skills.reset();
	}
	else if (!m_allowed_skills.read(stream) || !m_preferred_skills.read(stream))
		return false;
	return true;
}

// A hero with the Scouting skill who sees the place is as good as a visit: from then on the player
// knows the four skills.
VA(0x00766d80, 0x239)
void t_magic_university::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_skill_mastery level = get_information_level();
	int             player = get_map()->get_local_player_number();

	if (level >= k_mastery_basic)
		m_visited_players[player] = true;
	if (!m_visited_players[player])
	{
		t_stationary_adventure_object::right_click(event, frame);
		return;
	}

	std::string             text = get_text("help_skills");
	t_hero_keyword_replacer replacer;
	int                     i;

	for (i = 0; i < m_skills.size(); i++)
		replacer.add_skill(t_skill(m_skills[i], k_mastery_basic));
	show_popup_text(replacer(text), event.screen_point);
}

VA(0x00766fc0, 0x33)
void t_magic_university::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_stationary_adventure_object::place(map, point);
	if (m_skills.empty())
		set_available_skills();
}

VA(0x00767000, 0x6a)
bool t_magic_university::write(std::streambuf& stream) const
{
	int i;

	for (i = 0; i < m_skills.size(); i++)
		put<unsigned char>(stream, m_skills[i]);
	return m_visited_players.write(stream);
}

int t_magic_university::get_version() const
{
	return k_version;
}

// After a visit the four skills count. Before it, all secondary skills of magic count that a hero
// can learn, so an unknown university looks better than a known one.
VA(0x00767070, 0x8a)
float t_magic_university::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (!player_can_afford(&army, k_price))
		return 0.0f;
	if (m_visited_players[get_player_number(army)])
		return sum_available_skill_values(army);

	float price = army.get_owner()->get_material_value(k_gold) * k_price;

	return ai_summed_skill_value(price, k_skill_healing, k_skill_summoning, &army);
}

VA(0x00767100, 0xd5)
float t_magic_university::sum_available_skill_values(t_creature_array const& army) const
{
	float total = 0.0f;
	int   i;
	int   j;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_const_hero();

		if (hero == NULL)
			continue;
		for (j = 0; j < k_skill_count; j++)
		{
			t_skill_type skill = m_skills[j];

			if (hero->get_skill(skill) == k_mastery_none && hero->can_learn(t_skill(skill, k_mastery_basic)))
			{
				float value = ai_value_of_skill_increase_minus_cost(hero, t_skill(skill, k_mastery_basic), k_price, &army, true);

				if (value > 0.0f)
					total += value;
			}
		}
	}
	return total;
}

VA(0x007671e0, 0xbd)
t_skill_type t_magic_university::get_best_compatible_skill(t_hero const* hero, t_creature_array const* army) const
{
	int const    price = k_price;
	t_skill_type best_skill = k_skill_none;
	float        best_value;
	int          i;

	if (!player_can_afford(army, price))
		return k_skill_none;
	best_value = 0.0f;
	for (i = 0; i < k_skill_count; i++)
	{
		t_skill_type skill = m_skills[i];

		if (hero->get_skill(skill) == k_mastery_none && hero->can_learn(t_skill(skill, k_mastery_basic)))
		{
			float value = ai_value_of_skill_increase_minus_cost(hero, t_skill(skill, k_mastery_basic), price, army, true);

			if (value > best_value)
			{
				best_value = value;
				best_skill = skill;
			}
		}
	}
	return best_skill;
}

VA(0x007672a0, 0xc3)
t_war_college::t_war_college(t_stationary_adventure_object const& object)
	: t_magic_university(object)
{
}

VA(0x00767430, 0x11)
t_skill_set const& t_war_college::get_default_available_skill_set()
{
	return get_skill_set(false, true, false, true);
}

VA(0x00767450, 0x8a)
float t_war_college::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (!player_can_afford(&army, k_price))
		return 0.0f;
	if (m_visited_players[get_player_number(army)])
		return sum_available_skill_values(army);

	float price = army.get_owner()->get_material_value(k_gold) * k_price;

	return ai_summed_skill_value(price, k_skill_offense, k_skill_diplomacy, &army);
}
