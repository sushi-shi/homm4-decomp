#include "precompiled.h"

#include "war_institute.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "creature_icon_window.h"
#include "dialog_war_institute.h"
#include "elements_of.h"
#include "external_string.h"
#include "font.h"
#include "hero.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "portrait_size.h"
#include "random.h"
#include "school_subtype.h"
#include "simple_dialog.h"
#include "skill_icon.h"
#include "skill_properties.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_window.h"

#include <assert.h>

namespace
{
	int const k_price = 2000;
	int const k_version = 1;

	DATA_AT(0x00ad2080)
	t_object_registration<t_war_institute> k_registration(k_adv_object_school, k_war_institute_subtype);
	DATA_AT(0x00ad2078)
	t_bitmap_group_cache const             k_bitmaps("dialog.war_institute"); // Dead in retail (never used)
}

VA(0x008c9c30, 0x18e)
t_war_institute::t_war_institute(std::string const& model_name)
	: t_single_use_object(model_name), m_allowed_skills(get_skill_set(true, true, false, true))
{
}

VA(0x008c9e50, 0x17a)
t_war_institute::t_war_institute(t_skill_set const& allowed_skills, std::string const& model_name)
	: t_single_use_object(model_name), m_allowed_skills(allowed_skills)
{
}

// Adds the skill, its name and the hero below each other to the dialog.
VA(0x008cae90, 0x423)
static void show_upgraded_hero_skill(t_hero* hero, t_skill skill, t_basic_dialog* dialog)
{
	t_screen_rect  rect;
	t_screen_point center;
	t_window*      window = new t_window(t_screen_rect(0, 0, 0, 0), t_window::k_invisible, dialog);
	t_window*      icon = new t_skill_icon(skill, t_screen_rect(0, 0, 40, k_skill_icon_size), window);

	center.x = icon->get_width() / 2;
	center.y = icon->get_height();
	center.y += 5;

	t_string_vector      lines;
	std::string          name = get_name(skill);
	t_cached_ptr<t_font> font = get_font(16);

	rect.left = 0;
	rect.top = 0;
	rect.right = font->wrap_text(lines, name.c_str(), 50, 100);
	rect.bottom = lines.size() * font->get_height();
	rect -= t_screen_point(rect.right / 2, 0);
	rect += center;

	t_text_window* text_window = new t_text_window(font, rect, window, name, t_pixel_24(0, 0, 0));

	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	center.y += 45;

	rect = t_screen_rect(0, 0, k_small_portrait_size, k_small_portrait_size);

	t_window* portrait = new t_creature_icon_window(rect, window, hero, false);

	rect = portrait->get_client_rect();
	rect -= t_screen_point(rect.width() / 2, 0);
	rect += center;
	portrait->move(rect);
	window->set_size_from_children();
	dialog->add_display_window(window, hero->get_name(false));
}

// Retail bug: no hero of a computer player learns here or at a library. ai_value_to_hero() is no
// number for all of them, see ai_average_of_upgradable_skill_value(), and the comparison below
// takes that for 0. What stands behind it is wrong, too, but never runs: the heroes would not pay,
// the dead ones would learn, and if the map allows no skill that a hero can improve, random() would
// divide by 0.
VA(0x008c9fd0, 0xeb8)
void t_war_institute::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                       t_adventure_frame* frame)
{
	t_hero* hero;

	if (army->get_owner_number() < 0)
		return;

	t_player* player = army->get_owner();

	if (player->is_computer())
	{
		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			if (!player_can_afford(army, k_price))
				return;

			t_hero* hero = (*army)[i].get_hero();

			if (hero == NULL || hero->has_visited(*this) || ai_value_to_hero(hero, army) <= 0.0f)
				continue;

			std::vector<t_skill> skills = get_upgradable_skills(hero);
			int                  index = random(0, skills.size() - 1);

			hero->learn_skill(skills[index]);
			hero->update_class();
			hero->set_visited(*this, true);
		}
		return;
	}

	std::vector<t_hero*> heroes;
	std::vector<t_hero*> eligible_heroes;
	t_creature_array*    creatures = &army->get_creatures();
	std::vector<t_skill> skills;
	std::string          name; // Dead in retail (never used)
	bool                 are_dead = true;
	bool                 has_heroes = false;
	int                  index = 0;
	int                  i;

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
		if (hero->has_visited(*this))
			continue;
		if (has_upgradable_skills(hero))
			eligible_heroes.push_back(hero);
	}

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_military)->play(get_sound_volume());
	if (eligible_heroes.empty())
	{
		std::string text;

		if (has_heroes && are_dead == true)
		{
			text = get_text("heroes_dead");
			if (text == "")
				text = k_text_dead_heroes_ineligible;
			ok_dialog(text, get_dialog_bottom(point));
		}
		else if (heroes.size() > 0)
		{
			text = get_text("Empty");
			ok_dialog(text, get_dialog_bottom(point));
		}
		else
		{
			text = get_text("need_hero");
			ok_dialog(text, get_dialog_bottom(point));
		}
		play_music(music);
		return;
	}

	std::vector<t_hero*> buyers;

	buyers = select_heroes_dialog(heroes, eligible_heroes, frame, army);
	if (buyers.size() == 0)
	{
		play_music(music);
		return;
	}

	t_counted_ptr<t_basic_dialog> dialog;

	dialog = new t_basic_dialog(NULL);
	dialog->set_text(get_text("paid"));
	for (i = 0; i < buyers.size(); i++)
	{
		skills = get_upgradable_skills(buyers[i]);
		index = random(0, skills.size() - 1);
		buyers[i]->learn_skill(skills[index], army->get_owner());
		show_upgraded_hero_skill(buyers[i], skills[index], dialog);
		buyers[i]->set_visited(*this, true);
	}
	dialog->add_ok_button();
	dialog->open();
	dialog->run_modal();
	play_music(music);
}

VA(0x008cb2c0, 0x22f)
void t_war_institute::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	std::string text;

	if (visited())
		text = get_text("help");
	else
		text = get_text("help");
	show_popup_text(text, event.screen_point);
}

VA(0x008cb4f0, 0x1f8)
std::vector<t_skill> t_war_institute::get_upgradable_skills(t_hero* hero) const
{
	std::vector<t_skill>           hero_skills = hero->get_upgradable_skills();
	std::vector<t_skill>           result;
	std::vector<t_skill>::iterator skill;
	int                            i;

	result.reserve(hero_skills.size());

	t_skill_set const* sets[] = {&m_preferred_skills, &m_allowed_skills};

	for (i = 0; i < ELEMENTS_OF(sets); i++)
	{
		t_skill_set const* set = sets[i];

		for (skill = hero_skills.begin(); skill != hero_skills.end(); skill++)
		{
			if ((*set)[skill->type])
				result.push_back(*skill);
		}
		if (!result.empty())
			break;
	}
	return result;
}

bool t_war_institute::has_upgradable_skills(t_hero* hero) const
{
	std::vector<t_skill>           skills = hero->get_upgradable_skills();
	std::vector<t_skill>::iterator skill;

	assert((m_allowed_skills | m_preferred_skills) == m_allowed_skills);
	for (skill = skills.begin(); skill != skills.end(); skill++)
	{
		if (m_allowed_skills[skill->type])
			return true;
	}
	return false;
}

VA(0x008cb6f0, 0xd3)
std::vector<t_hero*> t_war_institute::select_heroes_dialog(std::vector<t_hero*> const& heroes,
                                                           std::vector<t_hero*> const& accepted_heroes, t_adventure_frame* frame,
                                                           t_army* army)
{
	t_counted_ptr<t_dialog_war_institute> dialog;

	dialog = new t_dialog_war_institute(frame);
	dialog->init_dialog(heroes, accepted_heroes, *this, army);
	dialog->run_modal();
	return dialog->get_selected_heroes();
}

void t_war_institute::visit(t_hero* hero)
{
}

int t_war_institute::get_version() const
{
	return k_version;
}

VA(0x008cb7d0, 0x8d)
bool t_war_institute::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	int base_version;

	if (version < 0 || version > k_version)
		return false;
	if (version >= 1)
	{
		base_version = get<int>(stream);
		if (!m_allowed_skills.read(stream) || !m_preferred_skills.read(stream))
			return false;
	}
	else
		base_version = version;
	if (!t_single_use_object::read(stream, type, base_version))
		return false;
	return true;
}

VA(0x008cb860, 0x76)
bool t_war_institute::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_version)
		return false;
	if (version >= 1)
	{
		if (!m_allowed_skills.read(stream) || !m_preferred_skills.read(stream))
			return false;
	}
	return true;
}

VA(0x008cb8e0, 0x73)
bool t_war_institute::write(std::streambuf& stream) const
{
	put<int>(stream, t_single_use_object::get_version());
	if (!m_allowed_skills.write(stream) || !m_preferred_skills.write(stream))
		return false;
	return t_single_use_object::write(stream);
}

VA(0x008cb960, 0x5b)
float t_war_institute::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (!player_can_afford(&army, k_price))
		return 0.0f;
	return (ai_average_of_upgradable_skill_value(k_price, k_skill_offense, k_skill_diplomacy, &army, this)
	        + ai_average_of_upgradable_skill_value(k_price, k_skill_tactics, k_skill_nobility, &army, this)) * 0.5f;
}

VA(0x008cb9c0, 0x46)
float t_war_institute::ai_value_to_hero(t_hero const* hero, t_creature_array const* army) const
{
	return (ai_average_of_upgradable_skill_value(hero, k_price, k_skill_offense, k_skill_diplomacy, army, this)
	        + ai_average_of_upgradable_skill_value(hero, k_price, k_skill_tactics, k_skill_nobility, army, this)) * 0.5f;
}
