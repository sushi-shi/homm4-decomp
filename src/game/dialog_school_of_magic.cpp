#include "precompiled.h"

#include "dialog_school_of_magic.h"

#include "adventure_frame.h"
#include "army.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "button_cache.h"
#include "creature_select_window.h"
#include "dialog_magic_university.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "player.h"
#include "replace_keywords.h"
#include "single_use_object.h"
#include "skill_button.h"
#include "skill_properties.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"

static int const k_price = 2000;

DATA_AT(0x00ab9cb8)
static t_bitmap_group_cache const k_bitmaps("dialog.school_of_magic");

VA(0x006efc00, 0x156)
t_dialog_school_of_magic::t_dialog_school_of_magic(t_adventure_frame* frame)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
	m_skill_frames = k_skill_frames.get();
}

VA(0x006eff00, 0x138)
void t_dialog_school_of_magic::create_skill_toggle_buttons(t_screen_rect rect, t_skill skill, t_window* parent, int index)
{
	t_handler_1<t_button*> handler;
	t_toggle_button*       button = new t_toggle_button(rect.top_left(), parent, true);

	create_skill_button(button, skill, m_skill_frames, false);
	handler = add_2nd_argument(bound_handler(*this, &t_dialog_school_of_magic::choose_skill), index);
	button->set_click_handler(handler);
	m_skill_buttons.add(button);
}

// Builds the dialog of a school that teaches one of two skills at basic level: the two skills
// as a pair of toggle buttons, and the heroes of the army, all disabled at first. Choosing the
// first skill at the end enables and selects every hero who may learn it; the price, 2000 gold
// for each selected hero, and the state of the learn button follow from that.
VA(0x006f0040, 0x1be2)
t_dialog_school_of_magic::init_dialog(std::vector<t_hero*> const& heroes, t_single_use_object const& object,
                                      t_army* army, t_skill_type first_skill, t_skill_type second_skill)
{
	t_screen_rect         rect;
	t_screen_point        origin(0, 0);
	t_screen_point        position;
	t_bitmap_layer const* layer;
	t_window*             background;
	t_window*             window;
	t_text_window*        text_window;
	t_button*             button;
	t_help_block const&   help = get_help_block("shared");

	m_player = army->get_owner();
	m_object = &object;
	m_price = 0;
	m_funds = m_player->get_funds()[k_gold];
	m_skills[0] = first_skill;
	m_skills[1] = second_skill;
	m_skill_index = 0;
	m_bitmaps = k_bitmaps.get();
	m_rejected_text = object.get_text("rejected");

	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("background");
	background = new t_bitmap_layer_window(layer, origin, this);
	origin = -layer->get_rect().top_left();
	layer = m_bitmaps->find("gold_icon");
	window = new t_bitmap_layer_window(layer, origin, background);

	std::string text;

	text = object.get_text("name");
	rect = m_bitmaps->find("text_title")->get_rect();
	text_window = new t_text_window(get_font(22), rect, this, text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text = object.get_text("initial");
	rect = m_bitmaps->find("text_dialog")->get_rect() + origin;
	text_window = new t_text_window(get_font(18), rect, background, text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("text_gold")->get_rect() + origin;
	m_price_window = new t_text_window(get_font(rect.height()), rect, background, format_string("%i", m_price),
	                                   t_pixel_24(0, 0, 0));
	m_price_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_price_window->set_justification(k_justify_center);

	t_skill                skill;
	t_handler_1<t_button*> handler;

	skill.type = m_skills[0];
	skill.mastery = k_mastery_basic;
	rect = m_bitmaps->find("icon_1")->get_rect() + origin;
	create_skill_toggle_buttons(rect, skill, background, 0);
	text = get_name(skill);
	rect = m_bitmaps->find("text_icon_1")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height() / 2), rect, background, text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	skill.type = m_skills[1];
	skill.mastery = k_mastery_basic;
	rect = m_bitmaps->find("icon_2")->get_rect() + origin;
	create_skill_toggle_buttons(rect, skill, background, 1);
	text = get_name(skill);
	rect = m_bitmaps->find("text_icon_2")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height() / 2), rect, background, text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	position = m_bitmaps->find("hero_portraits")->get_rect().top_left() + origin;
	m_hero_window = new t_creature_select_window(position, false, background);
	for (int i = 0; i < heroes.size(); i++)
	{
		m_hero_window->add(heroes[i], false, false);
		m_hero_window->enable(i, false);
		m_hero_window->set_help_text(i, heroes[i]->get_name(false));
	}
	m_hero_window->set_handler(bound_handler(*this, &t_dialog_school_of_magic::hero_selection_change));

	position = m_bitmaps->find("purchase_icon")->get_rect().top_left() + origin;
	m_buy_button = new t_button(k_learn_button.get(), position, background, "");
	handler = bound_handler(*this, &t_dialog_school_of_magic::buy_clicked);
	m_buy_button->set_click_handler(handler);
	set_help(m_buy_button, help, "learn");
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));
	position = m_bitmaps->find("close_button")->get_rect().top_left() + origin;
	button = new t_button(g_ok_button.get(), position, background, "");
	handler = bound_handler(*this, &t_dialog_school_of_magic::close_clicked);
	button->set_click_handler(handler);
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
	choose_skill(NULL, 0);
	hero_selection_change(NULL, NULL);
}

VA(0x006f1c30, 0x46a)
void t_dialog_school_of_magic::choose_skill(t_button* button, int index)
{
	if (button != NULL)
	{
		if (!button->is_pressed())
			return;
	}
	else
		m_skill_buttons.select(index);
	m_skill_index = index;
	m_price = 0;

	std::string rejected_text = m_object->get_text("help.rejected");

	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		m_hero_window->enable(i, false);
		m_hero_window->set_help_text(i, rejected_text);

		t_hero* hero = m_hero_window->get_creature(i)->get_hero();

		if (hero->has_visited(*m_object))
		{
			m_hero_window->set_help_text(i, m_object->get_text("help_visited"));
			continue;
		}
		if (hero->get_skill(m_skills[index]) > k_mastery_none)
		{
			m_hero_window->set_help_text(i, m_object->get_text("help.already_knows"));
			continue;
		}
		if (hero->get_primary_skill_count() >= k_primary_skill_limit)
			continue;
		m_hero_window->enable(i, true);
		m_hero_window->set_help_text(i, hero->get_name(false));
		if (m_hero_window->is_selected(i))
			m_price += k_price;
	}
	m_price_window->set_text(format_string("%i", m_price));
	m_hero_window->select_all();
}

VA(0x006f20a0, 0x313)
void t_dialog_school_of_magic::buy_clicked(t_button* button)
{
	bool                 has_learned = false;
	std::vector<t_hero*> heroes;
	t_skill              skill = t_skill(m_skills[m_skill_index], k_mastery_basic);

	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (m_hero_window->is_selected(i) && m_hero_window->is_enabled(i))
		{
			t_hero* hero = m_hero_window->get_creature(i)->get_hero();

			hero->learn_skill(skill, m_player);
			hero->set_visited(*m_object, true);
			heroes.push_back(hero);
			has_learned = true;
		}
	}
	m_player->spend(k_gold, m_price);
	m_funds = m_player->get_funds()[k_gold];
	if (has_learned)
	{
		std::string text = replace_keywords(m_object->get_text("paid"), "%skill_name", get_name(skill));

		display_skill(skill, this, heroes, text);
	}
	choose_skill(NULL, m_skill_index);
}

VA(0x006f23c0, 0x381)
void t_dialog_school_of_magic::hero_selection_change(t_creature_select_window* window, t_creature_stack* creature)
{
	m_price = 0;
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (m_hero_window->is_enabled(i) && m_hero_window->is_selected(i))
		{
			t_hero* hero = m_hero_window->get_creature(i)->get_hero(); // Dead in retail (never read)

			m_price += k_price;
		}
	}
	m_price_window->set_text(format_string("%i", m_price));
	if (m_price > m_funds || m_price == 0)
	{
		m_buy_button->enable(false);
		if (m_price > m_funds)
			m_buy_button->set_help_balloon_text(m_object->get_text("help.denied"));
		else if (m_price == 0)
			m_buy_button->set_help_balloon_text("");
	}
	else
	{
		m_buy_button->enable(true);
		m_buy_button->set_help_balloon_text(m_object->get_text("help.learn"));
	}
}

void t_dialog_school_of_magic::close_clicked(t_button* button)
{
	m_modal_result = 0;
	close();
}

// Evidence: folded with t_dialog_choose_lord::close_dialog.
void t_dialog_school_of_magic::close_dialog()
{
	if (is_open())
		close_clicked(NULL);
}
