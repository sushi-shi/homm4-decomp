#include "precompiled.h"

#include "beastmaster_hut.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "basic_dialog.h"
#include "dialog_beastmaster.h"
#include "dialog_magic_university.h"
#include "hero.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "popup_window.h"
#include "replace_keywords.h"
#include "select_skill_from_set.h"
#include "simple_dialog.h"
#include "skill.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

#include <assert.h>
#include <ctype.h>

namespace
{
	int const k_witch_hut_subtype = 6;
	int const k_beastmaster_hut_subtype = 7;
	int const k_version = 1;

	DATA_AT(0x00aa1448)
	t_object_registration<t_beastmaster_hut> k_registration(k_adv_object_school, k_beastmaster_hut_subtype);
	DATA_AT(0x00aa1444)
	t_object_registration<t_witch_hut>       k_witch_registration(k_adv_object_school, k_witch_hut_subtype);
}

VA(0x0058ab00, 0x186)
t_beastmaster_hut::t_beastmaster_hut(t_stationary_adventure_object const& object)
	: t_stationary_adventure_object(object), m_allowed_skills(~t_skill_set()), m_skill(k_skill_none)
{
}

VA(0x0058ad30, 0x14c)
void t_beastmaster_hut::show_dialog(std::string const& text, t_level_map_point_2d point)
{
	t_counted_ptr<t_basic_dialog> dialog;

	dialog = new t_basic_dialog(NULL);
	dialog->set_text(replace_keywords(text, m_skill, k_mastery_basic));
	dialog->add_skill(t_skill(m_skill, k_mastery_basic), false);
	dialog->add_ok_button();
	dialog->open(get_dialog_bottom(point));
	dialog->run_modal();
}

VA(0x0058ae80, 0xb8d)
void t_beastmaster_hut::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                         t_adventure_frame* frame)
{
	int                  learner_count = 0;
	t_creature_array*    creatures = &army->get_creatures();
	bool                 is_known = false;
	std::vector<t_hero*> heroes;
	std::vector<t_hero*> selected_heroes;
	std::string          name; // Dead in retail (never used)
	int                  player = army->get_owner_number();
	t_hero*              hero;
	int                  i;

	if (player >= 0)
		m_visited_players[player] = true;
	else
		return;

	t_player* owner = army->get_owner();

	if (owner->is_computer())
	{
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			hero = (*creatures)[i].get_hero();
			// Retail bug: a dead hero learns, too. The heroes of a person must be alive.
			if (hero == NULL || hero->get_primary_skill_count() >= k_primary_skill_limit || hero->get_skill(m_skill) >= k_mastery_basic)
				continue;
			if (ai_wants_primary_skill(hero, m_skill, army))
			{
				hero->learn_skill(t_skill(m_skill, k_mastery_basic));
				hero->update_class();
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
		if (hero->get_skill(m_skill) > k_mastery_none)
			is_known = true;
		else if (hero->get_primary_skill_count() < k_primary_skill_limit)
			learner_count++;
	}
	if (!has_heroes)
	{
		ok_dialog(get_text("no_heroes"), get_dialog_bottom(point));
		return;
	}
	if (are_dead)
	{
		ok_dialog(get_text("dead_heroes"), get_dialog_bottom(point));
		return;
	}
	if (learner_count == 0)
	{
		if (is_known)
			show_dialog(get_text("already_known"), point);
		else
			show_dialog(get_text("cannot_learn"), point);
		return;
	}

	t_counted_ptr<t_dialog_beastmaster> dialog;

	dialog = new t_dialog_beastmaster(heroes, m_skill, get_text("initial"), frame, *this);

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_university)->play(get_sound_volume());
	if (dialog->run_modal() == 0)
	{
		play_music(music);
		return;
	}
	play_music(music);
	selected_heroes = dialog->get_selected_heroes();
	display_skill(t_skill(m_skill, k_mastery_basic), frame, selected_heroes,
	              replace_keywords(get_text("accept"), m_skill, k_mastery_basic));
}

VA(0x0058ba90, 0x169)
std::string t_beastmaster_hut::get_balloon_help() const
{
	if (!m_visited_players[get_map()->get_local_player_number()])
		return get_name();
	return replace_keywords(get_text("name_visited"), m_skill, k_mastery_basic);
}

VA(0x0058bc00, 0x3c0)
void t_beastmaster_hut::right_click(t_mouse_event const& event, t_adventure_frame* frame)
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

	std::string text;

	text = get_text("help_visited");
	text = replace_keywords(text, m_skill, k_mastery_basic);

	t_window*                     main_window = t_window::get_main_window();
	t_screen_point                point = event.screen_point;
	t_counted_ptr<t_basic_dialog> dialog;

	point = main_window->to_client(point);

	t_popup_window* popup = new t_popup_window(point, main_window);

	popup->set_cursor(frame->get_cursor(false));
	dialog = new t_basic_dialog(popup);
	dialog->add_skill(t_skill(m_skill, k_mastery_basic), false);
	assert(!text.empty());
	text[0] = toupper(text[0]);
	dialog->set_text(text);
	dialog->open(t_screen_point(0, 0), main_window->get_client_rect() - point, true, k_align_top, false);
	popup->fit_to_parent_rect();
}

VA(0x0058bfc0, 0x11)
t_skill_set const& t_beastmaster_hut::get_default_available_skill_set()
{
	return get_skill_set(true, false, false, true);
}

int t_beastmaster_hut::get_version() const
{
	return k_version;
}

VA(0x0058bfe0, 0x94)
bool t_beastmaster_hut::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 1)
	{
		m_skill = k_skill_none;
		m_allowed_skills = get_default_available_skill_set();
		m_preferred_skills.reset();
		return true;
	}
	m_skill = static_cast<t_skill_type>(get<unsigned char>(stream));
	return m_visited_players.read(stream);
}

VA(0x0058c080, 0xa6)
bool t_beastmaster_hut::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_version)
		return false;
	m_skill = k_skill_none;
	if (version >= 1)
	{
		if (!m_allowed_skills.read(stream) || !m_preferred_skills.read(stream))
			return false;
	}
	else
	{
		m_allowed_skills = get_default_available_skill_set();
		m_preferred_skills.reset();
	}
	return true;
}

VA(0x0058c130, 0xf0)
void t_beastmaster_hut::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_stationary_adventure_object::place(map, point);
	if (m_skill == k_skill_none)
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
		m_skill = select_skill_from_set(skills, m_preferred_skills);
	}
}

VA(0x0058c220, 0x4e)
bool t_beastmaster_hut::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, m_skill);
	return m_visited_players.write(stream);
}

// Retail bug: the hut of the witch has no function of its own for this, as the School of War has
// beside the School of Magic. So as long as a computer player does not know the skill of that hut,
// it counts for the skills of might, which nobody can learn there.
VA(0x0058c270, 0xe2)
float t_beastmaster_hut::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (m_visited_players[get_player_number(army)])
	{
		t_skill skill(m_skill, k_mastery_basic);
		float   total = 0.0f;
		int     i;

		for (i = 0; i < t_creature_array::k_size; i++)
		{
			t_hero const* hero = army[i].get_const_hero();

			if (hero == NULL || hero->get_primary_skill_count() >= k_primary_skill_limit || hero->get_skill(m_skill) >= k_mastery_basic
			    || !ai_wants_primary_skill(hero, m_skill, &army))
				continue;
			total += ai_value_of_skill_increase(hero, skill, &army, true);
		}
		return total;
	}
	return ai_summed_primary_skill_value(0.0f, true, &army, NULL);
}

VA(0x0058c360, 0xc0)
t_witch_hut::t_witch_hut(t_stationary_adventure_object const& object)
	: t_beastmaster_hut(object)
{
}

VA(0x0058c4c0, 0x11)
t_skill_set const& t_witch_hut::get_default_available_skill_set()
{
	return get_skill_set(true, false, true, false);
}
