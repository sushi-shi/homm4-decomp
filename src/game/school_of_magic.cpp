#include "precompiled.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "dialog_school_of_magic.h"
#include "external_string.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "school_of_magic.h"
#include "select_skill_from_set.h"
#include "simple_dialog.h"
#include "skill.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	int const k_price = 2000;
	int const k_school_of_magic_subtype = 2;
	int const k_school_of_war_subtype = 3;
	int const k_map_version = 1;
	int const k_version = 2;

	DATA_AT(0x00ac3200)
	t_object_registration<t_school_of_magic> k_registration(k_adv_object_school, k_school_of_magic_subtype);
	DATA_AT(0x00ac31fc)
	t_object_registration<t_school_of_war>   k_school_of_war_registration(k_adv_object_school, k_school_of_war_subtype);
}

VA(0x00819340, 0x17b)
t_school_of_magic::t_school_of_magic(std::string const& model_name)
	: t_single_use_object(model_name), m_allowed_skills(~t_skill_set()), m_first_skill(k_skill_none), m_second_skill(k_skill_none)
{
}

VA(0x00819560, 0xb30)
void t_school_of_magic::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                         t_adventure_frame* frame)
{
	std::vector<t_hero*> heroes;
	bool                 can_buy = false;
	bool                 are_dead = true;
	t_creature_array*    creatures = &army->get_creatures();
	std::string          name; // Dead in retail (never used)
	int const            price = k_price;
	t_hero*              hero;
	bool                 has_heroes;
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
		// Retail bug: has_visited is not asked, neither here nor in sum_available_skill_values, so
		// a hero of the computer can come back and buy the second skill too.
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			t_hero* hero = (*army)[i].get_hero();

			if (hero == NULL)
				continue;
			if (!player_can_afford(army, price))
				break;

			float first_value = ai_value_of_skill_increase_minus_cost(hero, t_skill(m_first_skill, k_mastery_basic), price, army, true);
			float second_value = ai_value_of_skill_increase_minus_cost(hero, t_skill(m_second_skill, k_mastery_basic), price, army, true);
			t_skill_type skill;

			if (first_value > second_value)
			{
				if (first_value <= 0.0f)
					continue;
				skill = m_first_skill;
			}
			else
			{
				if (second_value <= 0.0f)
					continue;
				skill = m_second_skill;
			}
			hero->learn_skill(t_skill(skill, k_mastery_basic));
			hero->update_class();
			army->get_owner()->spend(k_gold, price);
			hero->set_visited(*this, true);
		}
		return;
	}
	has_heroes = false;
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
		if (hero->get_primary_skill_count() >= k_primary_skill_limit)
			continue;
		if (hero->get_skill(m_first_skill) > k_mastery_none && hero->get_skill(m_second_skill) > k_mastery_none)
			continue;
		if (hero->has_visited(*this))
			continue;
		can_buy = true;
	}

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_university)->play(get_sound_volume());

	std::string text;

	if (!has_heroes)
	{
		text = get_text("Empty");
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}
	if (are_dead == true)
	{
		text = get_text("heroes_dead");
		if (text == "")
			text = k_text_dead_heroes_ineligible;
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}
	if (!can_buy)
	{
		if (heroes.size() > 0)
		{
			text = get_text("Empty");
			ok_dialog(text, get_dialog_bottom(point));
		}
		else
		{
			text = get_text("Empty");
			ok_dialog(text, get_dialog_bottom(point));
		}
		play_music(music);
		return;
	}
	select_heroes_dialog(heroes, frame, army);
	play_music(music);
}

t_skill_set const& t_school_of_magic::get_default_available_skill_set()
{
	return get_skill_set(true, false, true, false);
}

int t_school_of_magic::get_version() const
{
	return k_version;
}

VA(0x0081a090, 0x123)
bool t_school_of_magic::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 1)
	{
		m_allowed_skills = get_default_available_skill_set();
		m_preferred_skills.reset();
		return true;
	}
	if (version == 1)
		t_single_use_object::read(stream, type, 0);
	else
	{
		int base_version = get<int>(stream);

		if (!t_single_use_object::read(stream, type, base_version))
			return false;
	}
	m_first_skill = static_cast<t_skill_type>(get<unsigned char>(stream));
	m_second_skill = static_cast<t_skill_type>(get<unsigned char>(stream));
	return m_visited_players.read(stream);
}

VA(0x0081a1c0, 0xab)
bool t_school_of_magic::read_from_map(std::streambuf& stream, t_progress_handler* handler)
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

VA(0x0081a270, 0x1f7)
void t_school_of_magic::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_single_use_object::place(map, point);
	if (m_first_skill == k_skill_none)
	{
		t_skill_set skills = m_allowed_skills & map.get_allowed_skills();

		if (skills.none())
		{
			skills = m_allowed_skills;
			if (skills.none())
			{
				skills = map.get_allowed_skills();
				if (skills.none())
					skills = get_default_available_skill_set();
			}
		}
		m_first_skill = select_skill_from_set(skills, m_preferred_skills);
		skills[m_first_skill] = false;
		m_preferred_skills[m_first_skill] = false;
		if (skills.none())
		{
			skills = m_allowed_skills;
			skills[m_first_skill] = false;
			if (skills.none())
			{
				skills = map.get_allowed_skills();
				skills[m_first_skill] = false;
				if (skills.none())
				{
					skills = get_default_available_skill_set();
					skills[m_first_skill] = false;
				}
			}
		}
		m_second_skill = select_skill_from_set(skills, m_preferred_skills);
	}
}

VA(0x0081a470, 0xc8)
bool t_school_of_magic::write(std::streambuf& stream) const
{
	put<int>(stream, t_single_use_object::get_version());
	if (!t_single_use_object::write(stream))
		return false;
	put<unsigned char>(stream, m_first_skill);
	put<unsigned char>(stream, m_second_skill);
	return m_visited_players.write(stream);
}

void t_school_of_magic::select_heroes_dialog(std::vector<t_hero*> const& heroes, t_adventure_frame* frame, t_army* army)
{
	t_counted_ptr<t_dialog_school_of_magic> dialog;

	dialog = new t_dialog_school_of_magic(frame);
	dialog->init_dialog(heroes, *this, army, m_first_skill, m_second_skill);
	dialog->run_modal();
}

void t_school_of_magic::visit(t_hero* hero)
{
}

float t_school_of_magic::sum_available_skill_values(t_creature_array const& army) const
{
	float total = 0.0f;
	int   i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_hero();

		if (hero == NULL)
			continue;

		float first_value = ai_value_of_skill_increase_minus_cost(hero, t_skill(m_first_skill, k_mastery_basic), k_price, &army,
		                                                          true);
		float second_value = ai_value_of_skill_increase_minus_cost(hero, t_skill(m_second_skill, k_mastery_basic), k_price, &army,
		                                                           true);
		float value = first_value > second_value ? first_value : second_value;

		if (value > 0.0f)
			total += value;
	}
	return total;
}

VA(0x0081a540, 0x10e)
float t_school_of_magic::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (!player_can_afford(&army, k_price))
		return 0.0f;
	if (m_visited_players[get_player_number(army)])
		return sum_available_skill_values(army);
	return ai_summed_primary_skill_value(k_price, false, &army, this);
}

VA(0x0081a650, 0x240)
void t_school_of_magic::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_skill_mastery level = get_information_level();
	int             player = get_map()->get_local_player_number();

	if (level >= k_mastery_basic)
		m_visited_players[player] = true;
	if (!m_visited_players[player])
	{
		t_single_use_object::right_click(event, frame);
		return;
	}

	std::string             text = get_text("help_skills");
	t_hero_keyword_replacer replacer;

	replacer.add_skill(t_skill(m_first_skill, k_mastery_basic));
	replacer.add_skill(t_skill(m_second_skill, k_mastery_basic));
	show_popup_text(replacer(text), event.screen_point);
}

VA(0x0081a890, 0xc3)
t_school_of_war::t_school_of_war(std::string const& model_name)
	: t_school_of_magic(model_name)
{
}

t_skill_set const& t_school_of_war::get_default_available_skill_set()
{
	return get_skill_set(true, false, false, true);
}

VA(0x0081aa00, 0x10e)
float t_school_of_war::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (!player_can_afford(&army, k_price))
		return 0.0f;
	if (m_visited_players[get_player_number(army)])
		return sum_available_skill_values(army);
	return ai_summed_primary_skill_value(k_price, true, &army, this);
}
