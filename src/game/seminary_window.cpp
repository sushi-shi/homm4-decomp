#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_adventure_frame;

#include "seminary_window.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "button.h"
#include "button_cache.h"
#include "creature_array_window.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "player.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "skill_button.h"
#include "skill_properties.h"
#include "standard_fonts.h"
#include "stationary_adventure_object.h"
#include "tile_size.h"

static int const k_price = 2000;

DATA_AT(0x00ac3ba8)
extern t_bitmap_group_cache const k_magic_university_bitmaps("dialog.magic_university");
// Dead in retail (never read): the next two texts.
DATA_AT(0x00ac3b90)
static t_external_string const    k_text_name("seminary_name.misc");
DATA_AT(0x00ac3b78)
static t_external_string const    k_text_intro("intro_university.dialog");
DATA_AT(0x00ac3b60)
static t_external_string const    k_text_learned_skill("learned_skill_university.dialog");

// Retail bug: nothing asks whether a hero is alive, neither here nor before the hero learns. So a
// dead one can learn too.
static void copy_heroes(t_creature_array& destination, t_creature_array& source)
{
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = source[i].get_hero();

		if (hero == 0)
			continue;
		destination.add(hero, -1);
	}
}

VA(0x0083d7f0, 0x75d)
t_seminary_window::t_seminary_window(t_creature_array* army, t_creature_array* other_army,
                                     t_stationary_adventure_object const& object, std::string const& name,
                                     std::vector<t_skill_type> const& skill_types, t_window* parent, t_adventure_frame* frame)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame), m_object(&object)
{
	t_adventure_map* map = army->get_map();
	int              player_number = map->get_local_player_number();

	m_skill_types = skill_types;
	m_player = &map->get_local_player();
	m_skill_index = 0;
	m_hero = 0;
	if (army->get_owner_number() == player_number)
		copy_heroes(m_army_heroes, *army);
	if (other_army != 0 && other_army->get_owner_number() == player_number)
	{
		if (m_army_heroes.empty())
			copy_heroes(m_army_heroes, *other_army);
		else
			copy_heroes(m_other_heroes, *other_army);
	}
	create_background();
	create_rings();
	create_buttons();

	t_screen_rect  rect;
	t_text_window* title;

	rect = m_bitmaps->find("text_title")->get_rect();
	title = new t_text_window(get_font(rect.height()), rect, this, name, t_pixel_24(0, 0, 0));
	title->set_center_horizontal();

	t_screen_point origin;

	origin = m_background->get_screen_rect().top_left();
	origin = -to_client(origin);
	rect = m_bitmaps->find("text_dialog")->get_rect() + origin;
	m_text = new t_text_window(get_font(20), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_text->set_center_horizontal();
	m_army_window->select_first();
	choose_skill(0, 0);
}

VA(0x0083e140, 0x1ab)
void t_seminary_window::create_skill_buttons()
{
	t_screen_point origin;
	t_skill        skill;

	origin = m_background->get_screen_rect().top_left();
	origin = -to_client(origin);
	m_skill_button_group.clear();
	for (int i = 0; i < k_skill_count; i++)
	{
		skill = m_skills[i];

		t_screen_rect rect;

		rect = m_bitmaps->find(format_string("icon_%i", i + 1))->get_rect() + origin;
		create_skill_toggle_button(rect, skill, m_background, i);
	}
}

VA(0x0083e2f0, 0x177)
t_skill t_seminary_window::get_learnable_skill(t_hero& hero, t_skill skill)
{
	t_skill_type primary_skill = get_primary_skill(skill.type);

	if (hero.get_skill(primary_skill) == k_mastery_none
	    && hero.get_primary_skill_count() == k_primary_skill_limit)
		return skill;
	while (!hero.can_learn(skill) && hero.get_skill(skill.type) < skill.mastery)
	{
		std::vector<t_skill> const& requirements = get_requirements(skill);
		int                         i;

		for (i = 0; i < requirements.size(); i++)
		{
			int j;

			// Another of the skills may already lead to the one that is needed.
			for (j = k_skill_count; j-- != 0;)
			{
				if (m_skills[j] == requirements[i])
				{
					m_skills[j] = get_learnable_skill(hero, m_skills[j]);
					if (m_skills[j] == requirements[i])
						break;
				}
			}
			if (j < 0)
			{
				skill = requirements[i];
				break;
			}
		}
		if (i == requirements.size())
			break;
	}
	return skill;
}

VA(0x0083e470, 0x156)
void t_seminary_window::select_skills(t_hero& hero)
{
	int i;

	assert(m_skill_types.size() == k_skill_count);
	for (i = 0; i < k_skill_count; i++)
	{
		m_skills[i].type = m_skill_types[i];
		m_skills[i].mastery = k_mastery_basic;
	}

	int                         university = m_object->get_global_id();
	t_university_diploma const* diploma = hero.get_diploma(university);

	if (diploma != 0)
	{
		for (i = 0; i < k_skill_count; i++)
		{
			if (diploma->skills[i].mastery != k_mastery_none)
				m_skills[i] = diploma->skills[i];
		}
	}
	for (i = 0; i < k_skill_count; i++)
	{
		m_skills[i] = get_learnable_skill(hero, m_skills[i]);
		m_skill_texts[i]->set_text(get_name(m_skills[i]));
	}
}

VA(0x0083e5d0, 0x413)
void t_seminary_window::create_background()
{
	t_screen_point        origin(0, 0);
	t_bitmap_layer const* layer;
	t_window*             window; // the parent keeps each of them

	m_bitmaps = k_magic_university_bitmaps.get();
	m_skill_frames = k_skill_frames.get();
	m_funds = m_player->get_funds()[k_gold];
	m_price = 0;
	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("background");
	m_background = new t_bitmap_layer_window(layer, origin, this);
}

VA(0x0083e9f0, 0x4b4)
void t_seminary_window::create_rings()
{
	t_screen_point        origin;
	t_bitmap_layer const* layer;
	t_window*             window; // the parent keeps each of them

	origin = -m_background->get_screen_rect().top_left();
	origin = to_client(origin);

	t_screen_rect rect;

	rect = m_bitmaps->find("hero_ring_portraits")->get_rect() + origin;
	if (m_other_heroes.empty())
	{
		layer = m_bitmaps->find("single_ring_background");
		window = new t_bitmap_layer_window(layer, origin, m_background);
		m_army_window = new t_creature_array_window(layer->get_rect().top_left() + origin, &m_army_heroes,
		                                            t_creature_array_window::k_layout_single, 0, m_background, m_frame, false,
		                                            false);
		m_other_army_window = 0;
	}
	else
	{
		t_screen_point point;

		layer = m_bitmaps->find("double_ring_background");
		window = new t_bitmap_layer_window(layer, origin, m_background);
		point = rect.top_left();
		m_army_window = new t_creature_array_window(point, &m_army_heroes, t_creature_array_window::k_layout_upper, 0,
		                                            m_background, m_frame, false, false);
		point.y += m_army_window->get_frame_height();
		m_other_army_window = new t_creature_array_window(point, &m_other_heroes, t_creature_array_window::k_layout_lower, 0,
		                                                 m_background, 0, false);
		m_other_army_window->set_select_handler(bound_handler(*this, &t_seminary_window::hero_selection_change));
		m_other_army_window->set_allow_drags(false);
		m_other_army_window->move_before(m_army_window);
		m_other_army_window->link_selection(m_army_window);
	}
	m_army_window->set_select_handler(bound_handler(*this, &t_seminary_window::hero_selection_change));
	m_army_window->set_allow_drags(false);
}

VA(0x0083eeb0, 0xb89)
void t_seminary_window::create_buttons()
{
	t_screen_point      origin;
	t_help_block const& help = get_help_block("shared");
	int                 i;

	origin = m_background->get_screen_rect().top_left();
	origin = -to_client(origin);

	t_screen_rect rect;
	t_button*     button;

	rect = m_bitmaps->find("text_gold")->get_rect() + origin;
	m_price_window = new t_text_window(get_font(rect.height()), rect, m_background, format_string("%i", m_price),
	                                   t_pixel_24(0, 0, 0));
	m_price_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_price_window->set_justification(k_justify_center);

	rect = m_bitmaps->find("purchase_button")->get_rect();
	m_buy_button = new t_button(k_learn_button.get(), rect.top_left(), this, "");
	m_buy_button->set_click_handler(bound_handler(*this, &t_seminary_window::buy_clicked));
	set_help(m_buy_button, help, "learn");
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));

	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_seminary_window::close_clicked));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	assert(m_skill_types.size() == k_skill_count);
	for (i = 0; i < k_skill_count; i++)
	{
		m_skills[i].type = m_skill_types[i];
		m_skills[i].mastery = k_mastery_basic;
	}

	std::string text;

	for (i = 0; i < k_skill_count; i++)
	{
		t_counted_ptr<t_text_window> text_window;

		text = get_name(m_skills[i]);
		rect = m_bitmaps->find(format_string("text_icon_%i", i + 1))->get_rect() + origin;
		text_window = new t_text_window(get_font(rect.height() / 2), rect, m_background, text, t_pixel_24(0, 0, 0));
		text_window->set_justification(k_justify_center);
		text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_skill_texts[i] = text_window;
	}
	create_skill_buttons();
}

void t_seminary_window::enable_learn(bool enabled)
{
	if (enabled)
		m_price = k_price;
	else
		m_price = 0;
	m_price_window->set_text(format_string("%i", m_price));
	if (m_price > m_funds || m_price == 0)
		m_buy_button->enable(false);
	else
		m_buy_button->enable(true);
}

VA(0x0083fa40, 0xaf4)
void t_seminary_window::set_text()
{
	t_skill     wanted_skill(m_skill_types[m_skill_index], k_mastery_basic);
	t_skill     skill = m_skills[m_skill_index];
	std::string text;

	if (m_hero == 0)
	{
		text = m_object->get_text("university_no_heroes");
		enable_learn(false);
	}
	else
	{
		if (m_hero->get_skill(skill.type) >= skill.mastery)
		{
			int                         university = m_object->get_global_id();
			t_university_diploma const* diploma = m_hero->get_diploma(university);

			if (diploma == 0 || diploma->skills[m_skill_index] != skill)
				text = m_object->get_text("university_skill_known");
			else
				text = m_object->get_text("university_learned_here");
			enable_learn(false);
		}
		else if (m_player->get_funds()[k_gold] < k_price)
		{
			text = m_object->get_text("university_no_money");
			enable_learn(false);
		}
		else if (m_hero->get_skill(get_primary_skill(skill.type)) == k_mastery_none
		         && m_hero->get_primary_skill_count() == k_primary_skill_limit)
		{
			text = m_object->get_text("university_brain_full");
			enable_learn(false);
		}
		else if (!m_hero->can_learn(skill))
		{
			std::vector<t_skill> const& requirements = get_requirements(skill);

			text = m_object->get_text("university_not_qualified");
			text = replace_keywords(text, "%required_skill_name", get_name(requirements.front()));
			enable_learn(false);
		}
		else if (skill != wanted_skill)
		{
			text = m_object->get_text("university_alternate_skill");
			enable_learn(true);
		}
		else
		{
			text = m_object->get_text("university_legal_skill");
			enable_learn(true);
		}
		text = replace_keywords(text, m_hero);
	}
	text = replace_keywords(text, "%skill_name", get_name(skill));
	text = replace_keywords(text, "%advanced_skill_name", get_name(wanted_skill));
	m_text->set_text(text);
}

VA(0x00840540, 0x174)
void t_seminary_window::create_skill_toggle_button(t_screen_rect rect, t_skill skill, t_window* parent, int index)
{
	t_handler_1<t_button*> handler;
	t_toggle_button*       button = new t_toggle_button(rect.top_left(), parent, true);

	create_skill_button(button, skill, m_skill_frames, false);
	handler = add_2nd_argument(bound_handler(*this, &t_seminary_window::choose_skill), index);
	button->set_click_handler(handler);
	if (m_skill_buttons[index])
		m_skill_buttons[index]->close();
	m_skill_buttons[index] = button;
	m_skill_button_group.add(button);
}

VA(0x008406c0, 0x5c)
void t_seminary_window::hero_selection_change(t_creature_array_window* window, int index)
{
	if (index < 0)
		return;

	t_creature_array* army = window->get_army();

	m_hero = (*army)[index].get_hero();
	select_skills(*m_hero);
	create_skill_buttons();
	choose_skill(0, m_skill_index);
}

// A button that is released again changes nothing. The first variable is not used.
//
// Evidence: the debug build builds a local of eight bytes in front of the condition. With it size
// and calls are those of the debug build, and buy_clicked, which has this function inside, keeps
// its variables where the game has them. The class t_skill is chosen, not proven: a
// t_screen_point or a t_map_point_2d fits all five releases and the debug build as well.
VA(0x00840720, 0x4a)
void t_seminary_window::choose_skill(t_button* button, int index)
{
	t_skill skill;

	if (button != 0)
	{
		if (!button->is_pressed())
			return;
	}
	else
		m_skill_button_group.select(index);
	m_skill_index = index;
	set_text();
}

// The width of the window is asked for in front of the new dialog and not used.
//
// Evidence: the debug build has two calls there. The first one returns 16 bytes, the second one
// takes them, and its result is thrown away. Of the inline functions of that build only
// get_client_rect with width or height does this; width is chosen, not proven, and all five
// releases fit both.
VA(0x00840770, 0x385)
void t_seminary_window::buy_clicked(t_button* button)
{
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}

	t_skill skill = m_skills[m_skill_index];

	m_player->spend(k_gold, m_price);
	m_funds = m_player->get_funds()[k_gold];

	std::string     text = replace_keywords(k_text_learned_skill, "%skill_name", get_name(skill));
	t_basic_dialog* dialog;

	text = replace_keywords(text, m_hero);
	get_client_rect().width();
	dialog = new t_basic_dialog(0);
	dialog->set_text(text);
	dialog->add_skill(skill, false);
	dialog->add_creature(*m_hero, false);
	dialog->add_ok_button();
	dialog->open(true);
	dialog->run_modal();

	int university = m_object->get_global_id();

	m_hero->learn_skill(skill, m_player);
	m_hero->add_diploma(university, m_skill_index, skill);
	choose_skill(0, m_skill_index);
}

void t_seminary_window::close_clicked(t_button* button)
{
	close();
}

VA(0x00840b10, 0x15)
void t_seminary_window::close_dialog()
{
	if (is_open())
		close_clicked(0);
}
