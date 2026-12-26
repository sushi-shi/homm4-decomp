#include "precompiled.h"

#include "adventure_frame.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button_cache.h"
#include "creature_select_window.h"
#include "external_string.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "owned_adv_object.h"
#include "replace_keywords.h"
#include "skill.h"
#include "skill_button.h"
#include "skill_icon.h"
#include "skill_properties.h"
#include "standard_fonts.h"
#include "text_window.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "dialog_beastmaster.h"

DATA_AT(0x00ab8038)
static t_external_string const k_text_already_known("already_known.beastmaster");
DATA_AT(0x00ab8020)
static t_external_string const k_text_brain_full("brain_full.beastmaster");
DATA_AT(0x00ab8018)
static t_bitmap_group_cache const k_bitmaps("dialog.beastmaster");
t_button_cache const              k_learn_button("button.learn");
t_button_cache const              k_close_button("button.close");

// All heroes that can learn the skill are selected at first. One that has it already or knows five
// primary skills cannot be selected, and its help says why.
VA(0x0066ef60, 0x18bb)
t_dialog_beastmaster::t_dialog_beastmaster(std::vector<t_hero*> const& heroes, t_skill_type skill, std::string const& text,
                                           t_adventure_frame* frame, t_stationary_adventure_object const& object)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame), m_heroes(heroes)
{
	t_screen_rect                rect;
	t_screen_point               origin(0, 0);
	t_screen_point               position(0, 0);
	t_cached_ptr<t_bitmap_group> frames;
	t_bitmap_layer const*        layer;
	t_window*                    background;
	t_window*                    window; // the parent keeps each of them
	t_text_window*               text_window;
	t_button*                    button;
	t_help_block const&          help = get_help_block("shared");

	m_bitmaps = k_bitmaps.get();
	frames = k_skill_frames.get();
	m_skill = skill;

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

	std::string window_text;

	window_text = object.get_text("name");
	rect = m_bitmaps->find("title")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, background, window_text, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	window_text = replace_keywords(text, skill, k_mastery_basic);
	rect = m_bitmaps->find("text_dialog")->get_rect() + origin;
	text_window = new t_text_window(get_font(20), rect, background, window_text, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	rect = m_bitmaps->find("skill_icon")->get_rect() + origin;
	layer = frames->find("released");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, rect.top_left() - position, background);
	position = frames->find("icon")->get_rect().top_left();
	window = new t_skill_icon(t_skill(skill, k_mastery_basic), rect + position, background);

	rect = m_bitmaps->find("skill_text")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height() / 2), rect, background, get_name(t_skill(skill, k_mastery_basic)),
	                                t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	text_window->set_center_vertical();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	t_screen_point point;

	point = m_bitmaps->find("hero_portraits")->get_rect().top_left() + origin;
	m_hero_window = new t_creature_select_window(point, false, background);
	for (int i = 0; i < heroes.size(); i++)
	{
		m_hero_window->add(heroes[i], false, false);
		m_hero_window->set_help_text(i, heroes[i]->get_name(false));
		if (heroes[i]->get_skill(skill) >= k_mastery_basic)
		{
			m_hero_window->enable(i, false);
			window_text = replace_keywords(k_text_already_known, heroes[i]);
			window_text = replace_keywords(window_text, t_skill(skill, k_mastery_basic));
			m_hero_window->set_help_text(i, window_text);
		}
		else if (heroes[i]->get_primary_skill_count() >= k_primary_skill_limit)
		{
			m_hero_window->enable(i, false);
			window_text = replace_keywords(k_text_brain_full, heroes[i]);
			m_hero_window->set_help_text(i, window_text);
		}
	}
	m_hero_window->select_all();
	m_hero_window->set_handler(bound_handler(*this, &t_dialog_beastmaster::selection_change));

	t_handler_1<t_button*> handler;

	point = m_bitmaps->find("learn_button")->get_rect().top_left() + origin;
	m_learn_button = new t_button(k_learn_button.get(), point, background, "");
	handler = bound_handler(*this, &t_dialog_beastmaster::learn_clicked);
	m_learn_button->set_click_handler(handler);
	set_help(m_learn_button, help, "learn");
	point = m_bitmaps->find("close_button")->get_rect().top_left() + origin;
	button = new t_button(g_ok_button.get(), point, background, "");
	handler = bound_handler(*this, &t_dialog_beastmaster::close_clicked);
	button->set_click_handler(handler);
	button->add_hotkey(t_key_event(k_key_enter));
	set_help(button, help, "ok");

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

void t_dialog_beastmaster::close_clicked(t_button* button)
{
	m_modal_result = 0;
	close();
}

// Evidence: folded with t_dialog_choose_lord::close_dialog.
void t_dialog_beastmaster::close_dialog()
{
	if (is_open())
		close_clicked(0);
}

// Retail bug: this learn_skill does not look for a class, as the one of the altar does. It shows
// only at a Witch's Hut. One level in a new primary skill is never enough for the class of a pair,
// but it can be the third level beside a pair of schools of magic, and three make an Archmage. That
// hero keeps the old class until it learns the next skill. A hero of the computer gets it at once.
VA(0x00670940, 0xaf)
void t_dialog_beastmaster::learn_clicked(t_button* button)
{
	m_modal_result = 1;
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (!m_hero_window->is_selected(i))
			continue;

		t_hero* hero = m_hero_window->get_creature(i)->get_hero();

		m_selected_heroes.push_back(hero);
		hero->learn_skill(t_skill(m_skill, k_mastery_basic));
	}
	m_modal_result = 1;
	close();
}

VA(0x006709f0, 0x7e)
void t_dialog_beastmaster::selection_change(t_creature_select_window* window, t_creature_stack* creature)
{
	int i;

	for (i = 0; i < m_hero_window->get_count(); i++)
	{
		if (m_hero_window->is_selected(i))
			break;
	}
	m_learn_button->enable(i < m_hero_window->get_count());
}
