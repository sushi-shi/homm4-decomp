#include "precompiled.h"

#include "dialog_charm.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "button.h"
#include "button_cache.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_select_window.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "external_string.h"
#include "format_string.h"
#include "key_event.h"
#include "keyword_replacer.h"
#include "replace_keywords.h"
#include "skill_icon.h"
#include "standard_fonts.h"
#include "text_window.h"

DATA_AT(0x00ab8cd8)
static t_bitmap_group_cache const k_bitmaps_charm_or_diplomacy("dialog.charm_or_diplomacy");
DATA_AT(0x00ab8cd0)
static t_bitmap_group_cache const k_bitmaps_charm_and_diplomacy("dialog.charm_and_diplomacy");
DATA_AT(0x00ab8cb8)
static t_external_string const k_text_charm_title("charm_title.charmdialog");
DATA_AT(0x00ab8ca0)
static t_external_string const k_text_diplomacy_title("diplomacy_title.charmdialog");
DATA_AT(0x00ab8c88)
static t_external_string const k_text_diplomacy("diplomacy.charmdialog");
DATA_AT(0x00ab8c70)
static t_external_string const k_text_charm("charm.charmdialog");
DATA_AT(0x00ab8c58)
static t_external_string const k_text_charm_and_diplomacy("charm_and_diplomacy.charmdialog");
DATA_AT(0x00ab8c40)
static t_external_string const k_text_diplomacy_help("diplomacy_help.misc");
DATA_AT(0x00ab8c28)
static t_external_string const k_text_diplomacy_button_help("diplomacy_button_help.misc");
DATA_AT(0x00ab8c10)
static t_external_string const k_text_diplomacy_and_charm_help("diplomacy_and_charm_help.misc");
DATA_AT(0x00ab8bf8)
static t_external_string const k_text_charm_but_not_diplomacy("charm_but_not_diplomacy.misc");
DATA_AT(0x00ab8be0)
static t_external_string const k_text_close_help("close_help.misc");

VA(0x00699960, 0xb0a)
t_dialog_charm::t_dialog_charm(t_creature_array const& diplomacy_creatures, t_creature_array const& charmed_creatures,
                               t_skill_mastery diplomacy, t_skill_mastery charm, int funds, t_window* parent)
	: t_window(k_invisible, parent)
{
	t_screen_rect rect;
	t_screen_rect parent_rect;
	bool          has_title = false;

	if (diplomacy_creatures.empty() || charmed_creatures.empty())
	{
		m_bitmaps = k_bitmaps_charm_or_diplomacy.get();
		has_title = true;
	}
	else
		m_bitmaps = k_bitmaps_charm_and_diplomacy.get();

	rect = m_bitmaps->get_rect();
	parent_rect = parent->get_client_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_screen_point        position(0, 0);
	t_screen_point        origin;
	t_bitmap_layer const* layer;
	t_window*             window; // the parent keeps each of them
	t_window*             background;

	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = m_bitmaps->find("background");
	origin = layer->get_rect().top_left();
	background = new t_bitmap_layer_window(layer, position, this);
	set_primary_text(background, origin, diplomacy_creatures, charmed_creatures);
	if (has_title)
	{
		layer = m_bitmaps->find("title");

		std::string text;

		if (diplomacy_creatures.empty())
			text = k_text_charm_title;
		else
			text = k_text_diplomacy_title;

		t_text_window* text_window =
			new t_text_window(get_font(20), layer->get_rect(), this, text, t_pixel_24(0, 0, 0));

		text_window->set_center_horizontal();
		text_window->set_center_vertical();
		text_window->set_drop_shadow(true, t_pixel_24(0, 0, 0));
	}
	if (!diplomacy_creatures.empty())
		set_diplomacy(background, origin, diplomacy_creatures, diplomacy, funds, !charmed_creatures.empty());
	if (!charmed_creatures.empty())
		set_charm(background, origin, charmed_creatures, charm, !diplomacy_creatures.empty());

	t_handler_1<t_button*> handler;
	t_button*              button;

	rect = m_bitmaps->find("close_button")->get_rect() - origin;
	button = new t_button(k_close_button.get(), rect.top_left(), background, "");
	handler = bound_handler(*this, &t_dialog_charm::close_clicked);
	button->set_click_handler(handler);
	button->set_help_balloon_text(k_text_close_help);
	button->add_hotkey(t_key_event(k_key_escape));
}

VA(0x0069a530, 0x340)
void t_dialog_charm::set_primary_text(t_window* parent, t_screen_point const& origin,
                                      t_creature_array const& diplomacy_creatures, t_creature_array const& charmed_creatures)
{
	m_diplomacy_cost = 0;
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (diplomacy_creatures[i].get_number() == 0)
			continue;
		m_diplomacy_cost +=
			diplomacy_creatures[i].get_creature()->get_traits().cost[k_gold] * diplomacy_creatures[i].get_number();
	}
	m_diplomacy_cost >>= 1;

	std::string    text;
	t_screen_rect  rect;
	t_text_window* text_window;

	if (charmed_creatures.empty())
		text = k_text_diplomacy;
	else if (diplomacy_creatures.empty())
		text = k_text_charm;
	else
		text = k_text_charm_and_diplomacy;
	text = replace_keywords(text, m_diplomacy_cost, k_gold);

	rect = m_bitmaps->find("text")->get_rect() - origin;
	text_window = new t_text_window(get_font(20), rect, parent, text, t_pixel_24(0, 0, 0));
	text_window->set_center_vertical();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
}

VA(0x0069a870, 0x155)
void t_dialog_charm::add_creatures(t_window* parent, t_screen_point const& origin, t_creature_array const& creatures,
                                   std::string const& name)
{
	t_screen_rect             rect;
	t_creature_select_window* window;

	rect = m_bitmaps->find(name)->get_rect() - origin;
	window = new t_creature_select_window(rect.top_left(), false, parent);

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (creatures[i].get_number() > 0)
		{
			int index = window->get_count();

			window->add(&creatures[i], false, false);
			window->set_help_text(index, creatures[i].get_name(false));
		}
	}
}

VA(0x0069a9d0, 0x917)
void t_dialog_charm::set_diplomacy(t_window* parent, t_screen_point const& origin, t_creature_array const& creatures,
                                   t_skill_mastery mastery, int funds, bool has_charm)
{
	t_screen_rect          rect;
	t_skill                skill;
	t_handler_1<t_button*> handler;
	std::string            text;
	std::string            help;
	t_bitmap_layer const*  layer;
	t_window*              window;
	t_text_window*         text_window;
	t_button*              button;

	help = k_text_diplomacy_help;
	help = replace_keywords(help, m_diplomacy_cost, k_gold);
	layer = m_bitmaps->find("gold_background");
	window = new t_bitmap_layer_window(layer, -origin, parent);
	window->set_help_balloon_text(help);
	layer = m_bitmaps->find("gold");
	window = new t_bitmap_layer_window(layer, -origin, parent);
	window->set_help_balloon_text(help);
	rect = m_bitmaps->find("gold_text")->get_rect() - origin;
	text = format_string("%i", m_diplomacy_cost);
	text_window = new t_text_window(get_font(rect.height()), rect, parent, text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("diplomacy")->get_rect() - origin;
	skill.type = k_skill_diplomacy;
	skill.mastery = mastery;
	window = new t_skill_icon(skill, rect, parent);
	add_creatures(parent, origin, creatures, "diplomacy_creatures");
	rect = m_bitmaps->find("buy_button")->get_rect() - origin;
	button = new t_button(k_buy_button.get(), rect.top_left(), parent, "");
	handler = bound_handler(*this, &t_dialog_charm::buy_clicked);
	button->set_click_handler(handler);
	button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));
	if (has_charm)
		button->set_help_balloon_text(k_text_diplomacy_and_charm_help);
	else
		button->set_help_balloon_text(k_text_diplomacy_button_help);
	if (funds < m_diplomacy_cost)
		button->enable(false);
}

DATA_AT(0x00ab8bc8)
static t_external_string const k_text_charm_help("charm_help.misc");

VA(0x0069b400, 0x420)
void t_dialog_charm::set_charm(t_window* parent, t_screen_point const& origin, t_creature_array const& creatures,
                               t_skill_mastery mastery, bool has_diplomacy)
{
	t_screen_rect          rect;
	t_skill                skill;
	t_handler_1<t_button*> handler;
	t_window*              window; // the parent keeps it
	t_button*              button;

	rect = m_bitmaps->find("charm")->get_rect() - origin;
	skill.type = k_skill_charm;
	skill.mastery = mastery;
	window = new t_skill_icon(skill, rect, parent);
	add_creatures(parent, origin, creatures, "charm_creatures");
	rect = m_bitmaps->find("ok_button")->get_rect() - origin;
	button = new t_button(g_ok_button.get(), rect.top_left(), parent, "");
	handler = bound_handler(*this, &t_dialog_charm::ok_clicked);
	button->set_click_handler(handler);
	if (has_diplomacy)
		button->set_help_balloon_text(k_text_charm_but_not_diplomacy);
	else
		button->set_help_balloon_text(k_text_charm_help);
	button->add_hotkey(t_key_event(k_key_enter));
}

VA(0x0069b820, 0x11)
void t_dialog_charm::buy_clicked(t_button* button)
{
	m_modal_result = k_result_buy;
	close();
}

void t_dialog_charm::close_clicked(t_button* button)
{
	m_modal_result = k_result_close;
	close();
}

VA(0x0069b840, 0x11)
void t_dialog_charm::ok_clicked(t_button* button)
{
	m_modal_result = k_result_ok;
	close();
}
