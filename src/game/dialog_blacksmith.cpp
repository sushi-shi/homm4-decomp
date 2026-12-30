#include "precompiled.h"

#include "dialog_blacksmith.h"

#include "abbreviate_number.h"
#include "adventure_frame.h"
#include "army.h"
#include "artifact.h"
#include "artifact_cost.h"
#include "artifact_keyword.h"
#include "artifact_spell_icon.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "button.h"
#include "button_cache.h"
#include "creature_array_window.h"
#include "creature_stack.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "player.h"
#include "portrait_size.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "town.h"
#include "town_type.h"

#include <stdio.h>

VA(0x00670b80, 0xbf)
t_dialog_blacksmith::t_dialog_blacksmith(t_adventure_frame* frame)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
}

// Builds the blacksmith's shop for an army, centred in the parent, with the picture that follows
// the pictures of the town types. The second item place always shows the special item; the other
// three places take the item list in order, and the five potions have places of their own. The
// buy button starts disabled, and the kingdom's gold is shortened to fit its field.
VA(0x00670d90, 0x1429)
t_dialog_blacksmith::init_dialog(t_window* parent, t_army* army, t_artifact const* potions, t_artifact const* items,
                                 t_artifact const* special_item, std::string const& title)
{
	t_screen_rect         rect;
	t_bitmap_layer const* layer;
	t_window*             window;
	t_window*             background;
	t_text_window*        text_window;
	t_button*             button;
	int                   i;

	m_army = army;
	m_player = army->get_owner();
	m_gold = m_player->get_funds()[k_gold];
	m_total_cost = 0;
	for (i = 0; i < k_item_count; i++)
	{
		m_items[i].m_count_window = NULL;
		m_items[i].m_is_used = false;
	}
	for (i = 0; i < k_potion_count; i++)
	{
		m_potions[i].m_count_window = NULL;
		m_potions[i].m_is_used = false;
	}
	m_selected_slot = t_creature_array::k_no_slot;
	m_army_was_shown = false;

	t_screen_rect parent_rect;

	m_bitmaps = k_blacksmith_background_bitmaps.get();
	parent_rect = get_parent()->get_client_rect();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_screen_point point(0, 0);

	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("background");
	background = new t_bitmap_layer_window(layer, point, this);
	point = -layer->get_rect().top_left();
	layer = m_bitmaps->find("border");
	window = new t_bitmap_layer_window(layer, point, background);

	m_item_bitmaps = k_blacksmith_picture_bitmaps[k_town_type_count].get();
	layer = m_item_bitmaps->find("bg_picture");
	rect = m_bitmaps->find("picture")->get_rect();
	window = new t_bitmap_layer_window(layer, rect.top_left(), this);
	layer = m_bitmaps->find("purchased_item_frame");
	background = new t_bitmap_layer_window(layer, point, background);

	rect = m_bitmaps->find("title_banner")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this, title, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();

	for (i = 0; i < k_item_count; i++)
	{
		t_artifact const* artifact;

		if (i == 1)
			artifact = special_item;
		else
			artifact = items++;
		create_item_display(*artifact, "item", window, &m_items[i], i);
	}
	for (i = 0; i < k_potion_count; i++)
	{
		create_item_display(*potions, "potion", window, &m_potions[i], i);
		potions++;
	}

	rect = m_bitmaps->find("kingdom_gold_text")->get_rect();
	m_gold_window = new t_text_window(get_font(16), rect, this, abbreviate_number(m_gold, rect.width()),
	                                  t_pixel_24(0, 0, 0));
	m_gold_window->set_justification(k_justify_center);
	rect = m_bitmaps->find("total_spent_text")->get_rect();
	m_total_cost_window = new t_text_window(get_font(22), rect, this, format_string("%i", m_total_cost),
	                                        t_pixel_24(0, 0, 0));
	m_total_cost_window->set_justification(k_justify_center);
	m_total_cost_window->set_center_vertical();

	t_screen_point      position;
	t_help_block const& help = get_help_block("shared");

	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_blacksmith::close_click));
	button->add_hotkey(t_key_event(k_key_enter));
	set_help(button, help, "ok");

	position = m_bitmaps->find("purchase_button_pressed")->get_rect().top_left();
	m_buy_button = new t_button(k_buy_button.get(), position, this, "");
	m_buy_button->set_click_handler(bound_handler(*this, &t_dialog_blacksmith::buy_click));
	m_buy_button->enable(false);
	set_help(m_buy_button, help, "buy");
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));
	create_creature_windows();
}

VA(0x006721c0, 0x352)
void t_dialog_blacksmith::create_creature_windows()
{
	t_creature_array_window::t_layout layout = t_creature_array_window::k_layout_single;
	t_window*                         window; // the parent keeps it
	t_screen_rect                     rect = m_bitmaps->find("army_display")->get_rect();
	t_screen_point                    point;

	point = rect.top_left();
	point.y += rect.height() / 2;
	assert(m_army != NULL);
	m_creature_window = new t_creature_array_window(rect.top_left(), &m_army->get_creatures(), layout, 0, this, m_frame,
	                                                true);
	m_creature_window->set_select_handler(bound_handler(*this, &t_dialog_blacksmith::hero_select));
	m_creature_window->set_double_click_handler(bound_handler(*this, &t_dialog_blacksmith::creature_double_click));
	point.y -= m_creature_window->get_height() / 2;
	m_creature_window->move(point);

	m_portrait = NULL;
	rect = m_bitmaps->find("hero_portrait")->get_rect();
	m_portrait = new t_bitmap_layer_window(NULL, rect.top_left(), this);

	t_bitmap_layer const* layer = m_bitmaps->find("large_portrait_frame");

	window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	m_creature_window->select_first();
	m_selected_slot = m_creature_window->get_selected_slot();
}

// One ware: a button with its picture, an arrow on each side for less and for more, the number and
// the price. The layers are named after the kind and the number, such as l_arrow_potion_1.
VA(0x00672520, 0x126a)
void t_dialog_blacksmith::create_item_display(t_artifact const& artifact, char* kind, t_window* parent,
                                              t_blacksmith_item_struct* item, int index)
{
	t_screen_rect         rect;
	char                  name[128];
	char                  item_name[128];
	char                  file_name[128];
	char                  icon_name[128];
	t_bitmap_layer const* layer;
	t_window*             window; // the parent keeps it

	sprintf(item_name, "%s_%d", kind, index + 1);
	rect = m_item_bitmaps->find(item_name)->get_rect();

	t_cached_ptr<t_button_bitmaps> bitmaps;

	sprintf(file_name, "dialog.blacksmith.%s.%s", get_keyword(artifact.get_icon()), kind);

	t_button_cache cache(file_name);

	bitmaps = cache.get();
	if (bitmaps.get() == NULL)
	{
		sprintf(file_name, "dialog.blacksmith.%s", get_keyword(artifact.get_icon()));
		cache = t_button_cache(file_name);
		bitmaps = cache.get();
	}
	item->m_button = new t_button(bitmaps, rect.top_left(), parent, "");
	item->m_button->enable(true);
	item->m_button->set_help_balloon_text(artifact.get_name(false));
	item->m_button->set_right_click_text(artifact.get_help_text());
	item->m_button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_dialog_blacksmith::item_clicked_up), item));
	item->m_button->update_size();

	sprintf(icon_name, "icon_%s_%d", kind, index + 1);

	t_screen_rect                icon_rect = m_item_bitmaps->find(icon_name)->get_rect();
	t_cached_ptr<t_bitmap_layer> icon = get_artifact_spell_icon(artifact, icon_rect.height());

	if (icon.get() != NULL)
	{
		icon_rect = parent->to_screen(icon_rect);
		icon_rect = item->m_button->to_client(icon_rect);
		new t_bitmap_layer_window(icon.get(), icon_rect.top_left(), item->m_button);
	}

	t_help_block const& help = get_help_block("blacksmith");

	sprintf(name, "l_arrow_%s", item_name);
	rect = m_item_bitmaps->find(name)->get_rect();
	item->m_down_button = new t_blacksmith_button(item->m_button, k_l_arrow.get(), rect.top_left(), parent, "");
	item->m_down_button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_dialog_blacksmith::item_clicked_down), item));
	set_help(item->m_down_button, help, "item_down");

	sprintf(name, "r_arrow_%s", item_name);
	rect = m_item_bitmaps->find(name)->get_rect();
	item->m_up_button = new t_blacksmith_button(item->m_button, k_r_arrow.get(), rect.top_left(), parent, "");
	item->m_up_button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_dialog_blacksmith::item_clicked_up), item));
	set_help(item->m_up_button, help, "item_up");

	item->m_artifact = artifact;
	item->m_is_used = true;
	item->m_count = 0;

	t_cached_ptr<t_bitmap_group> center_box = k_center_box.get();

	layer = center_box->find("box");
	sprintf(name, "number_%s", item_name);
	rect = m_item_bitmaps->find(name)->get_rect();

	t_screen_point point = rect.top_left();

	rect = center_box->find("box")->get_rect();
	rect += point;
	window = new t_bitmap_layer_window(layer, rect.top_left(), parent);
	item->m_count_window = new t_text_window(get_font(rect.height() * 2 / 3), rect, parent,
	                                         format_string("%i", item->m_count), t_pixel_24(0, 0, 0));
	item->m_count_window->set_center_horizontal();
	item->m_count_window->set_center_vertical();

	sprintf(name, "text_%s", item_name);
	rect = m_item_bitmaps->find(name)->get_rect();
	item->m_cost_window = new t_text_window(get_font(rect.height()), rect, parent,
	                                        format_string("%i", get_artifact_cost(item->m_artifact)), t_pixel_24(0, 0, 0));
	item->m_cost_window->set_justification(k_justify_center);
	item->m_cost_window->set_center_vertical();
}

VA(0x00673790, 0x17e)
void t_dialog_blacksmith::item_clicked_up(t_button* button, t_blacksmith_item_struct* item)
{
	if (item->m_count < 9999)
	{
		int cost = get_artifact_cost(item->m_artifact);

		item->m_count++;
		add_to_total_cost(cost);
		item->m_count_window->set_text(format_string("%i", item->m_count));
	}
}

VA(0x00673940, 0x179)
void t_dialog_blacksmith::item_clicked_down(t_button* button, t_blacksmith_item_struct* item)
{
	int cost = get_artifact_cost(item->m_artifact);

	if (item->m_count > 0)
	{
		item->m_count--;
		subtract_from_total_cost(cost);
		item->m_count_window->set_text(format_string("%i", item->m_count));
	}
}

void t_dialog_blacksmith::add_to_total_cost(int amount)
{
	m_total_cost += amount;
	m_total_cost_window->set_text(format_string("%i", m_total_cost));
	check_buy_button_disable();
}

void t_dialog_blacksmith::subtract_from_total_cost(int amount)
{
	m_total_cost -= amount;
	m_total_cost_window->set_text(format_string("%i", m_total_cost));
	check_buy_button_disable();
}

VA(0x00673ac0, 0x101)
void t_dialog_blacksmith::hero_select(t_creature_array_window* window, int slot)
{
	int selected_slot = t_creature_array::k_no_slot;

	selected_slot = m_creature_window->get_selected_slot();
	m_selected_slot = selected_slot;
	show_current_creature();
	m_buy_button->enable(true);
	check_buy_button_disable();
}

VA(0x00673bd0, 0x1e4)
void t_dialog_blacksmith::show_current_creature()
{
	t_creature_stack* stack = NULL;

	stack = get_selected_creature();
	if (stack == NULL)
		return;
	if (stack->get_number() == 0)
		return;
	m_portrait->set_bitmap(stack->get_portrait(k_large_portrait_size, false), false);
	m_portrait->set_help_balloon_text(stack->get_name(false));
}

t_creature_stack* t_dialog_blacksmith::get_selected_creature()
{
	t_creature_stack* stack = NULL;
	t_creature_array* army = m_creature_window->get_army();

	if (m_creature_window->get_selected_slot() < 0)
		return NULL;
	stack = &(*army)[m_creature_window->get_selected_slot()];
	return stack;
}

VA(0x00673dc0, 0x2fc)
void t_dialog_blacksmith::buy_click(t_button* button)
{
	t_creature_stack* stack = NULL;
	int               i = 0;
	int               j;

	if (m_total_cost > m_gold)
		return;
	stack = get_selected_creature();
	if (stack == NULL)
		return;

	for (i = 0; i < k_item_count; i++)
	{
		if (!m_items[i].m_is_used)
			continue;
		for (j = 0; j < m_items[i].m_count; j++)
			stack->add(m_items[i].m_artifact, true);
		m_items[i].m_count = 0;
		m_items[i].m_count_window->set_text(format_string("0"));
	}
	for (i = 0; i < k_potion_count; i++)
	{
		if (!m_potions[i].m_is_used)
			continue;
		for (j = 0; j < m_potions[i].m_count; j++)
			stack->add(m_potions[i].m_artifact, true);
		m_potions[i].m_count = 0;
		m_potions[i].m_count_window->set_text(format_string("0"));
	}
	m_player->spend(k_gold, m_total_cost);
	m_gold -= m_total_cost;
	subtract_from_total_cost(m_total_cost);
	m_total_cost_window->set_text(format_string("%i", m_total_cost));
	m_gold_window->set_text(abbreviate_number(m_gold, m_gold_window->get_width()));
}

VA(0x006740c0, 0xc7)
bool t_dialog_blacksmith::check_buy_button_disable()
{
	t_creature_stack* stack;

	if (m_creature_window->get_selected_slot() < 0)
	{
		m_buy_button->enable(false);
		return true;
	}
	stack = get_selected_creature();
	if (stack == NULL)
	{
		m_buy_button->enable(false);
		return true;
	}
	if (m_total_cost == 0)
	{
		m_buy_button->enable(false);
		return true;
	}
	if (m_total_cost > m_gold)
	{
		m_buy_button->enable(false);
		return true;
	}
	m_buy_button->enable(true);
	return false;
}

VA(0x00674190, 0x8)
void t_dialog_blacksmith::enemy_attack_handler()
{
	close();
}

// Retail bug: nothing calls m_creature_window->update() after the dialog of the army, as the town
// and the garrison do. A stack that the player has dismissed there still stands here and stays
// selected. Who buys now pays for nothing: an empty place does not keep an artifact.
VA(0x006741a0, 0x27a)
void t_dialog_blacksmith::creature_double_click(t_creature_array_window* window, int slot)
{
	if (m_selected_slot == t_creature_array::k_no_slot)
		return;

	t_counted_ptr<t_window> reference(this);

	m_frame->run_army_dialog(m_army, NULL, slot, false, bound_handler(*this, &t_dialog_blacksmith::enemy_attack_handler));
	if (!is_open())
	{
		m_frame->check_for_event_triggers();
		return;
	}
	m_army_was_shown = true;
	m_selected_slot = m_creature_window->get_selected_slot();
	t_creature_array* army = m_creature_window->get_army();

	if (army->empty())
	{
		close();
		m_frame->check_for_event_triggers();
		return;
	}
	check_buy_button_disable();
	if (m_selected_slot == t_creature_array::k_no_slot)
		m_creature_window->select_first();
	show_current_creature();
}

VA(0x00674420, 0x23)
void t_dialog_blacksmith::close_click(t_button* button)
{
	close();
	if (m_army_was_shown)
		m_frame->check_for_event_triggers();
}

VA(0x00674450, 0x2e)
void t_dialog_blacksmith::close_dialog()
{
	if (!is_open())
		return;
	close_click(NULL);
}

VA(0x00674480, 0x14f)
void t_dialog_blacksmith::on_materials_changed()
{
	if (!is_open())
		return;
	m_gold = m_player->get_funds()[k_gold];
	m_gold_window->set_text(abbreviate_number(m_gold, m_gold_window->get_width()));
	check_buy_button_disable();
}
