#include "precompiled.h"

#include "single_use_object.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "army.h"
#include "basic_dialog.h"
#include "external_string.h"
#include "hero.h"
#include "mouse_event.h"
#include "player.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"

t_external_string const k_text_dead_heroes_ineligible("dead_heroes_ineligible.misc");

void t_single_use_object::set_use_id(t_adventure_map& map)
{
	if (m_single_use_id < 0)
		m_single_use_id = map.get_new_single_use_id();
}

VA(0x008493c0, 0x22)
void t_single_use_object::initialize(t_adventure_map& map)
{
	set_use_id(map);
}

VA(0x008493f0, 0x127)
std::string t_single_use_object::add_icons(t_basic_dialog* dialog, std::string const& text,
                                           std::vector<t_hero*> const& heroes)
{
	return text;
}

// An army comes to an object that a hero can use once. Every living hero who has not been here
// visits it and is marked first; only then a human player is told the outcome, the first that
// applies of: all heroes ineligible, no heroes, all dead (with a general text if the object has
// none), all visited before, or the text for one or for several heroes. The checks for a new
// level follow the last text only; after one of the earlier messages they are left out.
VA(0x00849520, 0x98d)
void t_single_use_object::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                           t_adventure_frame* frame)
{
	t_creature_array&    creatures = army->get_creatures();
	std::vector<t_hero*> heroes;
	bool                 has_heroes = false;
	bool                 are_dead = true;
	bool                 are_ineligible = false;
	int                  i;
	t_hero*              hero;

	are_ineligible = are_all_heroes_ineligible(army);

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		hero = creatures[i].get_hero();
		if (hero == NULL)
			continue;
		has_heroes = true;
		if (hero->is_dead())
			continue;
		are_dead = false;
		if (hero->has_visited(*this))
			continue;
		visit(hero);
		heroes.push_back(hero);
		hero->set_visited(*this, true);
	}
	if (!army->get_owner()->is_computer())
	{
		std::string text;

		if (are_ineligible)
		{
			ok_dialog(get_text("heroes_full"), get_dialog_bottom(point));
			return;
		}
		if (!has_heroes)
		{
			ok_dialog(get_text("no_heroes"), get_dialog_bottom(point));
			return;
		}
		if (are_dead)
		{
			text = get_text("heroes_dead");
			if (text == "")
				text = k_text_dead_heroes_ineligible;
			ok_dialog(text, get_dialog_bottom(point));
			return;
		}
		if (heroes.size() == 0)
		{
			ok_dialog(get_text("visited"), get_dialog_bottom(point));
			return;
		}
		if (heroes.size() == 1)
			text = replace_keywords(get_text("one_hero"), heroes.front());
		else
			text = replace_keywords(get_text("several_heroes"), heroes);

		t_basic_dialog* dialog = new t_basic_dialog(NULL);

		text = add_icons(dialog, text, heroes);
		dialog->set_text(text);
		dialog->add_ok_button();
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(point));
		dialog->run_modal();
	}
	for (i = 0; i < heroes.size(); i++)
		heroes[i]->check_level(*get_map(), frame, army->get_owner());
}

bool t_single_use_object::are_all_heroes_ineligible(t_army* army) const
{
	return false;
}

VA(0x00849eb0, 0x81)
bool t_single_use_object::visited() const
{
	t_adventure_frame* frame = get_adventure_frame();
	t_army*            army = frame->get_selected_army();
	bool               has_visitor = false;
	bool               has_all = true;
	int                i;

	if (army == NULL)
		return false;

	t_creature_array& creatures = army->get_creatures();

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = creatures[i].get_hero();

		if (hero == NULL)
			continue;
		if (hero->has_visited(*this))
			has_visitor = true;
		else
			has_all = false;
	}
	return has_visitor && has_all;
}

t_external_string const k_text_visited("visited.object");

VA(0x0084a050, 0x1f3)
std::string t_single_use_object::get_balloon_help() const
{
	std::string result = t_stationary_adventure_object::get_name();

	if (visited())
	{
		result += " ";
		result += k_text_visited;
	}
	return result;
}

VA(0x0084a250, 0x272)
void t_single_use_object::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	std::string text;

	if (visited())
		text = get_text("help_visited");
	else
		text = get_text("help");
	show_popup_text(text, event.screen_point);
}

VA(0x0084a4d0, 0x39)
bool t_single_use_object::write(std::streambuf& stream) const
{
	put<int>(stream, m_single_use_id);
	return true;
}

bool t_single_use_object::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_single_use_id = get<int>(stream);
	return true;
}

VA(0x0084a510, 0x2d)
void t_single_use_object::place(t_adventure_map& map, t_adv_map_point const& point)
{
	set_use_id(map);
	t_stationary_adventure_object::place(map, point);
}
