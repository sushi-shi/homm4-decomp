#include "precompiled.h"

#include "adv_shrine.h"

#include "adv_object_model.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "enum_operators.h"
#include "format_string.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "map_version.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "popup_window.h"
#include "random.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "skill.h"
#include "skill_properties.h"
#include "sound.h"
#include "sound_configurations.h"
#include "spell_properties.h"
#include "spell_set.h"
#include "streambuf_operators.h"
#include "town_properties.h"

#include <assert.h>

namespace
{
	int const k_version = 1;
	int const k_map_version = k_shrine_map_version_with_spell_set_version;
	int const k_random_map_version = k_random_shrine_map_version_with_link;

	t_register_with_type<t_adv_shrine>         k_shrine_registration(k_adv_object_shrine);
	t_object_registration<t_random_adv_shrine> k_random_shrine_registration(k_adv_object_random_shrine);

	VA(0x0046b120, 0x1e6)
	std::string get_shrine_model_name(t_town_type alignment, int level)
	{
		assert(alignment >= 0 && alignment < k_town_type_count);
		assert(alignment != k_town_might);
		assert(level >= 1 && level <= 5);

		std::string result = "shrines.";

		result += k_town_keyword[alignment];
		result += ' ';
		result += format_string("%i", level);
		return result;
	}

	// If the map forbids all spells of the shrine, it teaches a forbidden one.
	VA(0x0046b310, 0x1f6)
	t_spell pick_spell(t_town_type alignment, int level, std::bitset<k_spell_count> const& allowed_spells, t_adventure_map& map)
	{
		assert(alignment >= 0 && alignment < k_town_type_count);
		assert(alignment != k_town_might);
		assert(level >= 1 && level <= 5);

		std::bitset<k_spell_count> choices;
		std::bitset<k_spell_count> spells;
		t_spell                    spell;

		for (spell = static_cast<t_spell>(0); spell < k_spell_count; enum_incr(spell))
			spells[spell] = ::get_spell_level(spell) == level && get_spell_alignment(spell) == alignment && is_teachable(spell);
		choices = spells;
		choices &= map.get_allowed_spells();
		choices &= allowed_spells;
		if (choices.none())
		{
			choices = spells;
			choices &= map.get_allowed_spells();
			if (choices.none())
				choices = spells;
		}
		choices = map.select_spells(choices);

		int number = random(choices.count());

		for (spell = static_cast<t_spell>(0); spell < k_spell_count; enum_incr(spell))
		{
			if (!choices[spell])
				continue;
			if (number-- == 0)
				break;
		}
		map.increment_spell_count(spell);
		return spell;
	}
}

VA(0x0046b510, 0x183)
t_adv_shrine::t_adv_shrine(t_town_type alignment, int level, t_spell spell)
	: t_stationary_adventure_object(get_shrine_model_name(alignment, level)), m_spell(spell)
{
	m_allowed_spells.set();
	assert(m_spell >= 0 && m_spell < k_spell_count);
	assert(get_alignment() == alignment);
	assert(get_spell_level() == level);
	assert(get_spell_alignment(m_spell) == alignment);
	assert(::get_spell_level(m_spell) == level);
}

VA(0x0046b740, 0x158)
t_adv_shrine::t_adv_shrine(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_stationary_adventure_object(model_name)
{
	m_allowed_spells.set();
	m_spell = k_spell_none;
}

t_skill_type t_adv_shrine::get_skill_type() const
{
	return static_cast<t_skill_type>(get_alignment() + k_skill_life);
}

// Every living hero of the army who does not have the spell in the book and can learn it
// learns it, and the shrine counts as visited by the owner. Only a player gets a dialog: it
// shows the spell and the heroes who have learned it. If nobody has, it says that the spell is
// known when one of them had it already, and else shows the skill that the spell asks for.
VA(0x0046b8a0, 0x788)
void t_adv_shrine::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                    t_adventure_frame* frame)
{
	bool                 is_known = false;
	std::vector<t_hero*> heroes;

	assert(m_spell >= 0 && m_spell < k_spell_count);

	t_creature_array& creatures = army->get_creatures();
	t_hero*           hero;
	int               i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		hero = creatures[i].get_hero();
		if (hero == NULL || hero->is_dead())
			continue;
		if (hero->in_spellbook(m_spell))
			is_known = true;
		else if (hero->learn_spell(m_spell))
			heroes.push_back(hero);
	}
	if (army->get_owner_number() >= 0)
		m_visited[army->get_owner_number()] = true;
	if (army->get_owner()->is_computer())
		return;

	std::string     text;
	std::string     title;
	t_basic_dialog* dialog = new t_basic_dialog(NULL);

	dialog->add_ok_button();
	title = get_text("name");
	title = replace_text(title);
	dialog->set_title(title);
	dialog->add_spell(m_spell, true);
	if (heroes.size() > 0)
	{
		text = get_text("initial");
		for (i = 0; i < heroes.size(); i++)
			dialog->add_creature(*heroes[i], false);
	}
	else if (is_known)
		text = get_text("empty");
	else
	{
		t_skill skill(get_skill_type(), get_skill_level());

		text = get_text("denied");
		dialog->add_skill(skill, true);
	}
	text = replace_text(text);
	dialog->set_text(text);
	dialog->open(get_dialog_bottom(point));

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_shrine)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}

VA(0x0046c030, 0x3ba)
std::string t_adv_shrine::replace_text(std::string text) const
{
	std::string level = format_string("%i", get_spell_level());
	t_skill     skill(get_skill_type(), get_skill_level());

	text = replace_keywords(text, "%skill_name", ::get_name(skill));
	text = replace_keywords(text, "%spell_level", level);
	text = replace_keywords(text, "%spell_name", get_spell_name(m_spell));
	text = replace_keywords(text, "%magic_type", get_alignment_name(get_alignment()));
	return text;
}

int t_adv_shrine::get_version() const
{
	return k_version;
}

VA(0x0046c3f0, 0x48)
bool t_adv_shrine::write(std::streambuf& stream) const
{
	put<t_spell>(stream, m_spell);
	m_visited.write(stream);
	return true;
}

VA(0x0046c440, 0x58)
bool t_adv_shrine::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_spell = get<t_spell>(stream);
	if (version > 0)
		m_visited.read(stream);
	return true;
}

VA(0x0046c4a0, 0xb0)
bool t_adv_shrine::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	if (version >= k_shrine_map_version_with_spell_set_version)
		::read(stream, m_allowed_spells);
	else if (version >= k_shrine_map_version_with_spells)
		read_version(stream, m_allowed_spells, 0);
	else
		m_allowed_spells.set();
	return true;
}

VA(0x0046c550, 0x235)
std::string t_adv_shrine::get_balloon_help() const
{
	std::string text = get_text("name");

	if (m_visited[get_map()->get_local_player_number()])
		text = get_text("name_visited");
	return replace_text(text);
}

VA(0x0046c790, 0x3e)
void t_adv_shrine::initialize(t_adventure_map& map)
{
	t_stationary_adventure_object::initialize(map);
	if (m_spell == k_spell_none)
		m_spell = pick_spell(get_alignment(), get_spell_level(), m_allowed_spells, map);
}

VA(0x0046c7d0, 0x47e)
void t_adv_shrine::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	std::string      text;
	t_adventure_map* map = get_map();
	int              player = map->get_local_player_number();

	if (get_information_level() >= k_mastery_basic)
		m_visited[player] = true;
	if (m_visited[player])
		text = get_text("help_visited");
	else
		text = get_text("help");
	if (text.empty())
		return;
	text = replace_text(text);
	if (!m_visited[player])
	{
		show_popup_text(text, event.screen_point);
		return;
	}

	t_window*                     main_window = t_window::get_main_window();
	t_screen_point                point = event.screen_point;
	t_counted_ptr<t_basic_dialog> dialog;

	point = main_window->to_client(point);

	t_popup_window* popup = new t_popup_window(point, main_window);

	popup->set_cursor(frame->get_cursor(false));
	dialog = new t_basic_dialog(popup);
	dialog->add_spell(m_spell, false);
	dialog->set_text(text);
	dialog->open(t_screen_point(0, 0), main_window->get_client_rect() - point, true, k_align_top, false);
	popup->fit_to_parent_rect();
}

VA(0x0046cc50, 0x134)
float t_adv_shrine::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	float value = 0;

	if (m_visited[get_player_number(army)])
	{
		// Retail bug: this sum is lost, so a computer player sees no value in a shrine that it has
		// visited, even if a hero could still learn the spell there.
		float value = 0;

		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			t_hero const* hero = army[i].get_const_hero();

			if (hero != NULL && !hero->in_spellbook(m_spell))
				value += ai_value_of_spell(hero, m_spell, &army, false);
		}
	}
	else
	{
		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			t_hero const* hero = army[i].get_const_hero();

			if (hero == NULL)
				continue;
			value += ai_value_of_generic_spell(hero, &army, get_alignment(), get_spell_level());
		}
	}
	return value;
}

VA(0x0046cd90, 0x163)
t_random_adv_shrine::t_random_adv_shrine(std::string const& model_name)
	: t_stationary_adventure_object(model_name), m_alignment(k_town_life), m_linkage_data(true)
{
	m_allowed_spells.set();
}

VA(0x0046cfd0, 0xbe)
bool t_random_adv_shrine::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_random_map_version)
		return false;
	if (version >= k_shrine_map_version_with_spell_set_version)
		::read(stream, m_allowed_spells);
	else if (version >= k_shrine_map_version_with_spells)
		read_version(stream, m_allowed_spells, 0);
	else
		m_allowed_spells.set();
	if (version >= k_random_shrine_map_version_with_link)
	{
		if (!m_linkage_data.read_from_map(stream))
			return false;
	}
	else
		m_linkage_data.reset();
	return true;
}

VA(0x0046d090, 0xe0)
bool t_random_adv_shrine::preplacement(t_adventure_map& map, int pass)
{
	if (t_stationary_adventure_object::preplacement(map, pass))
		return true;
	switch (m_linkage_data.get_link_alignment(map, pass))
	{
	case t_linkage_data::k_link_life:
		m_alignment = k_town_life;
		return false;
	case t_linkage_data::k_link_order:
		m_alignment = k_town_order;
		return false;
	case t_linkage_data::k_link_death:
		m_alignment = k_town_death;
		return false;
	case t_linkage_data::k_link_chaos:
		m_alignment = k_town_chaos;
		return false;
	case t_linkage_data::k_link_nature:
		m_alignment = k_town_nature;
		return false;
	case t_linkage_data::k_link_not_ready:
		return true;
	default:
		assert(false);
	case t_linkage_data::k_link_random:
		m_alignment = random(k_town_might);
		break;
	}
	return false;
}

VA(0x0046d170, 0xc4)
void t_random_adv_shrine::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_spell                     spell = pick_spell(m_alignment, get_spell_level(), m_allowed_spells, map);
	t_counted_ptr<t_adv_shrine> shrine = new t_adv_shrine(m_alignment, get_spell_level(), spell);

	shrine->place(map, point);
}
