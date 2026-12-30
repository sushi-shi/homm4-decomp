#include "precompiled.h"
#include "army_dialog_base.h"
#include "abbreviate_number.h"
#include "adv_artifact_pile.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "army.h"
#include "artifact.h"
#include "artifact_keyword.h"
#include "artifact_properties.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_cache_window.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "cached_grail_data_source.h"
#include "combat_model_window.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "drag_artifact.h"
#include "enum_operators.h"
#include "external_string.h"
#include "foreign_creature_array_window_controls.h"
#include "format_string.h"
#include "get_artifact_damage_modifier.h"
#include "handler.h"
#include "hero.h"
#include "hero_class_properties.h"
#include "hero_keyword_replacer.h"
#include "interface_help.h"
#include "luck_icon_window.h"
#include "main_window.h"
#include "morale_icon_window.h"
#include "player.h"
#include "portrait_size.h"
#include "replace_keywords.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "skill_icon.h"
#include "skill_properties.h"
#include "spellbook_window.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"
#include "town.h"

#include <algorithm>
#include <assert.h>
#include <memory.h>
#include <vector>

namespace
{
	// Never read.
	i32 k_max_army_windows = 5;
}

t_bitmap_group_cache g_army_layout("dialog.army.layout");
t_button_cache g_dismiss_button("button.dismiss");
static t_button_cache k_move_down_button("button.move_down");
static t_button_cache k_move_tombstone_down_button("button.move_tombstone_down");
static t_button_cache k_move_tombstone_up_button("button.move_tombstone_up");
t_external_string const k_text_not_applicable("not_applicable.dialog");
t_bitmap_group_cache g_hide_potion_button("button.hide_potion");

namespace
{
t_external_string const k_hot_key_cast_spell("cast_spell_army.hot_keys");
t_external_string const k_hot_key_dismiss_creatures("dismiss_creatures.hot_keys");
t_external_string const k_hot_key_split_creatures_army("split_creatures_army.hot_keys");
t_external_string const k_hot_key_loose_formation("loose_formation.hot_keys");
t_external_string const k_hot_key_tight_formation("tight_formation.hot_keys");
t_external_string const k_hot_key_square_formation("square_formation.hot_keys");
t_external_string const k_hot_key_biography("biography.hot_keys");

// An artifact of the backpack with its place there.
struct t_sorted_artifacts_index
{
	t_artifact artifact;
	i32        index;
};
}

// A button of the dialog's own bitmaps. The bitmaps lie relative to the point.
t_button* create_dialog_button(std::string const& name, t_cached_ptr<t_bitmap_group> bitmaps, t_window* parent,
                               t_screen_point point)
{
	t_bitmap_layer* layer;
	t_button*       button;
	t_window*       image;
	t_screen_rect   rect;

	layer = bitmaps->find(name + "_released");
	rect = layer->get_rect();
	button = new t_button(rect.top_left() + point, parent);
	image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
	button->set_released_image(image);
	layer = bitmaps->find(name + "_pressed");
	if (layer != NULL)
	{
		image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
		button->set_pressed_image(image);
	}
	else
	{
		layer = bitmaps->find(name + "_depressed");
		if (layer != NULL)
		{
			image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
			button->set_pressed_image(image);
		}
	}
	layer = bitmaps->find(name + "_disabled");
	if (layer != NULL)
	{
		image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
		button->set_disabled_image(image);
	}
	layer = bitmaps->find(name + "_highlighted");
	if (layer != NULL)
	{
		image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
		button->set_highlighted_image(image);
	}
	button->update_size();
	return button;
}

t_army_dialog_base::t_army_dialog_base(t_creature_array* creatures, t_army* army, t_adventure_frame* frame, i32 selected_slot)
	: t_bitmap_layer_window(NULL, t_screen_point(0, 0), frame), t_adventure_frame_listener(frame)
{
	m_bitmaps = g_army_layout.get();
	m_creatures = creatures;
	m_army = army;
	m_selected_army = NULL;
	m_selected_window = NULL;
	m_backpack_offset = 0;
	m_selected_slot = t_creature_array::k_no_slot;
	m_is_army_active = false;
	m_potions_are_hidden = false;

	t_screen_point  origin(0, 0);
	t_screen_point  position;
	t_bitmap_layer* layer = m_bitmaps->find("background");
	t_screen_rect   rect = layer->get_rect();
	t_screen_rect   parent_rect = frame->get_client_rect();

	rect += t_screen_point(parent_rect.width() / 2, parent_rect.height() / 2);
	rect -= rect.size() / 2;
	set_bitmap(layer, false);
	move(rect);
	set_drop_shadow(true);
	layer = m_bitmaps->find("hero_background");
	m_hero_background = new t_bitmap_layer_window(layer, origin, this);
	m_hero_windows.push_back(m_hero_background.get());
	layer = m_bitmaps->find("hero_inventory");
	m_hero_inventory = new t_bitmap_layer_window(layer, origin, this);
	m_hero_windows.push_back(m_hero_inventory.get());
	layer = m_bitmaps->find("creature_background");
	position = layer->get_rect().top_left();
	m_creature_background = new t_bitmap_layer_window(layer, origin, this);
	m_creature_windows.push_back(m_creature_background.get());
	rect = m_bitmaps->find("creature_box")->get_rect() - position;
	m_combat_model_window = new t_combat_model_window(rect, m_creature_background);
	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
		m_artifact_windows[slot] = NULL;
}

void t_army_dialog_base::on_close()
{
	cancel_drag();
}

void t_army_dialog_base::get_transfer_costs(i32& creature_cost, i32& army_cost) const
{
	creature_cost = 0;
	army_cost = 0;
}

// The ring of slots for the creatures that the dialog is about, and below it one for a second
// army if there is one. Alone, the ring takes the single layout, moves down by half of the room
// left under it, and the buttons that move a stack between the rings are hidden. With two, the
// button upwards is a tombstone if the lower army has only dead; the one downwards is a
// tombstone if the upper creatures are all dead, and else differs by whether they are an army.
void t_army_dialog_base::create_creature_windows()
{
	t_screen_point                    origin(0, 0);
	t_creature_array_window::t_layout layout;
	t_screen_rect                     button_rect;
	t_bitmap_layer*                   layer;
	t_screen_rect                     rect = m_bitmaps->find("creature_circles")->get_rect();
	t_help_block const&               help = get_help_block("army_screen");

	if (m_army == NULL)
	{
		layer = m_bitmaps->find("single_ring_background");
		m_ring_background = new t_bitmap_layer_window(layer, origin, this);
		layout = t_creature_array_window::k_layout_single;
		button_rect = m_bitmaps->find("single_split_button")->get_rect();
		m_split_button = new t_toggle_button(g_divide_single_button.get(), button_rect.top_left(), this, false, "");
		set_help(m_split_button, help, "split");
		m_split_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::divide_clicked));
	}
	else
	{
		layer = m_bitmaps->find("double_ring_background");
		m_ring_background = new t_bitmap_layer_window(layer, origin, this);
		layout = t_creature_array_window::k_layout_upper;
		button_rect = m_bitmaps->find("split_button")->get_rect();
		m_split_button = new t_toggle_button(g_divide_button.get(), button_rect.top_left(), this, false, "");
		set_help(m_split_button, help, "split");
		m_split_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::divide_clicked));
	}
	m_ring_background->move_to_back();
	m_split_button->add_hotkey(t_key_event(k_hot_key_split_creatures_army.c_str()[0]));

	i32 creature_cost = 0;
	i32 army_cost = 0;

	get_transfer_costs(creature_cost, army_cost);
	m_creature_window = new t_creature_array_window(rect.top_left(), m_creatures, layout, creature_cost, this, m_frame,
                                                 true);
	m_creature_window->set_select_handler(bound_handler(*this, &t_army_dialog_base::select));
	m_army_window = NULL;

	t_screen_rect  window_rect = m_creature_window->get_screen_rect();
	t_screen_point point;

	window_rect = to_client(window_rect);
	point.x = window_rect.left;
	point.y = window_rect.top + m_creature_window->get_frame_height();
	if (m_army == NULL)
	{
		m_move_up_button->set_visible(false);
		m_move_tombstone_up_button->set_visible(false);
		m_move_down_button->set_visible(false);
		m_move_tombstone_down_button->set_visible(false);
		m_move_garrison_down_button->set_visible(false);
		rect += t_screen_point(0, (rect.bottom - point.y) / 2);
		m_creature_window->move(rect);
		return;
	}
	m_move_up_button->set_visible(!m_army->is_graveyard());
	m_move_tombstone_up_button->set_visible(m_army->is_graveyard());
	if (m_creatures->is_graveyard())
	{
		m_move_tombstone_down_button->set_visible(true);
		m_move_garrison_down_button->set_visible(false);
		m_move_down_button->set_visible(false);
	}
	else
	{
		m_move_tombstone_down_button->set_visible(false);
		if (m_creatures->get_army() != NULL)
		{
			m_move_down_button->set_visible(true);
			m_move_garrison_down_button->set_visible(false);
		}
		else
		{
			m_move_down_button->set_visible(false);
			m_move_garrison_down_button->set_visible(true);
		}
	}
	m_army_window = new t_creature_array_window(point, &m_army->get_creatures(), t_creature_array_window::k_layout_lower,
                                             army_cost, this, m_frame, true);
	m_army_window->set_select_handler(bound_handler(*this, &t_army_dialog_base::select));
	m_army_window->move_before(m_creature_window);
	m_army_window->link_selection(m_creature_window);
}

t_button* t_army_dialog_base::create_button(std::string const& name, t_bitmap_group* bitmaps)
{
	t_bitmap_group* group;
	t_bitmap_layer* layer;
	t_button*       button;
	t_window*       image;
	t_screen_rect   rect;

	if (bitmaps != NULL)
		group = bitmaps;
	else
		group = m_bitmaps;
	layer = group->find(name + "_released");
	rect = layer->get_rect();
	button = new t_button(rect.top_left(), this);
	image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
	button->set_released_image(image);
	layer = group->find(name + "_pressed");
	image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
	button->set_pressed_image(image);
	layer = group->find(name + "_disabled");
	if (layer != NULL)
	{
		image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
		button->set_disabled_image(image);
	}
	layer = group->find(name + "_highlighted");
	if (layer != NULL)
	{
		image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
		button->set_highlighted_image(image);
	}
	return button;
}

t_toggle_button* t_army_dialog_base::create_toggle_button(std::string const& name)
{
	t_bitmap_layer*  layer;
	t_toggle_button* button;
	t_window*        image;
	t_screen_rect    rect;

	layer = m_bitmaps->find(name + "_released");
	rect = layer->get_rect();
	button = new t_toggle_button(rect.top_left(), this, true);
	image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
	button->set_released_image(image);
	layer = m_bitmaps->find(name + "_pressed");
	image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
	button->set_pressed_image(image);
	layer = m_bitmaps->find(name + "_disabled");
	if (layer != NULL)
	{
		image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
		button->set_disabled_image(image);
	}
	return button;
}

// The icons of the statistics, each at its layer in the bitmaps of the dialog. The four for
// attack and defense take their help from the block of the army screen, the others from the
// shared block. Then the windows for morale and luck, the portrait, which is a button, the
// icons of artifacts and skills, and the scrollbar, which starts without a range.
void t_army_dialog_base::create_icons()
{
	t_screen_point         origin(0, 0);
	t_help_block const&    help = get_help_block("shared");
	t_help_block const&    army_help = get_help_block("army_screen");
	t_bitmap_layer*        layer;
	t_bitmap_layer_window* window;

	layer = m_bitmaps->find("spell_points");
	m_spell_points_icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(m_spell_points_icon, help, "spell_points");
	layer = m_bitmaps->find("damage");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "damage");
	layer = m_bitmaps->find("hit points");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "hit_points");
	layer = m_bitmaps->find("move");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "adventure_movement");
	layer = m_bitmaps->find("speed");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "speed");
	layer = m_bitmaps->find("experience");
	m_experience_icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(m_experience_icon, help, "experience");
	layer = m_bitmaps->find("shots");
	m_shots_icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(m_shots_icon, help, "shots");
	layer = m_bitmaps->find("melee_attack");
	m_melee_attack_icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(m_melee_attack_icon, army_help, "melee_attack");
	layer = m_bitmaps->find("melee_defense");
	m_melee_defense_icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(m_melee_defense_icon, army_help, "melee_defense");
	layer = m_bitmaps->find("ranged_attack");
	m_ranged_attack_icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(m_ranged_attack_icon, army_help, "ranged_attack");
	layer = m_bitmaps->find("ranged_defense");
	m_ranged_defense_icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(m_ranged_defense_icon, army_help, "ranged_defense");

	t_screen_rect rect;

	rect = m_bitmaps->find("morale")->get_rect();
	m_morale_window = new t_morale_icon_window(rect, this);
	rect = m_bitmaps->find("luck")->get_rect();
	m_luck_window = new t_luck_icon_window(rect, this);
	rect = m_bitmaps->find("creature_portrait")->get_rect();
	m_portrait_button = new t_button(rect.top_left(), this);
	m_portrait_window = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), t_screen_point(0, 0),
                                                     m_portrait_button, false);
	layer = m_bitmaps->find("portrait_border");
	window = new t_bitmap_layer_window(layer, origin, this);
	m_portrait_button->set_released_image(m_portrait_window);
	m_portrait_button->enable(true);
	m_portrait_button->update_size();
	create_artifact_icons();
	create_skill_icons();
	rect = m_bitmaps->find("scrollbar")->get_rect();
	m_backpack_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), this, 0, 0, true);
	m_backpack_scrollbar->set_position(0);
	m_backpack_scrollbar->set_limits(0, 0);
	m_backpack_scrollbar->set_handler(bound_handler(*this, &t_army_dialog_base::scrollbar_move));
}

// The buttons of the dialog and their keys: Enter closes, the three formations, dismissing and
// the spellbook have keys from the texts of the game, and the arrow keys up and down move a
// stack between the two armies. Each of these two moves has its looks on one spot (plain,
// tombstone, and downwards also garrison), as the potions have their two buttons; which of
// them shows depends on the state of the dialog.
void t_army_dialog_base::create_buttons()
{
	t_screen_rect       rect;
	t_help_block const& help = get_help_block("army_screen");
	t_button*           button;

	rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	set_help(button, help, "ok");
	button->set_click_handler(bound_handler(*this, &t_army_dialog_base::close_click));
	button->add_hotkey(t_key_event(k_key_enter));

	t_handler_1<t_button*> handler;
	t_toggle_button*       toggle_button = create_toggle_button("loose");

	handler = bound_handler(*this, &t_army_dialog_base::formation_loose);
	toggle_button->set_click_handler(handler);
	m_formation_buttons.add(toggle_button);
	set_help(toggle_button, help, "spread");
	toggle_button->add_hotkey(t_key_event(k_hot_key_loose_formation.c_str()[0]));
	toggle_button = create_toggle_button("tight");
	handler = bound_handler(*this, &t_army_dialog_base::formation_tight);
	toggle_button->set_click_handler(handler);
	m_formation_buttons.add(toggle_button);
	set_help(toggle_button, help, "tight");
	toggle_button->add_hotkey(t_key_event(k_hot_key_tight_formation.c_str()[0]));
	toggle_button = create_toggle_button("square");
	handler = bound_handler(*this, &t_army_dialog_base::formation_square);
	toggle_button->set_click_handler(handler);
	m_formation_buttons.add(toggle_button);
	set_help(toggle_button, help, "square");
	toggle_button->add_hotkey(t_key_event(k_hot_key_square_formation.c_str()[0]));
	rect = m_bitmaps->find("dismiss")->get_rect();
	m_dismiss_button = new t_button(g_dismiss_button.get(), rect.top_left(), this, "");
	set_help(m_dismiss_button, help, "dismiss");
	m_dismiss_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::dismiss_creature));
	m_creature_windows.push_back(m_dismiss_button.get());
	m_dismiss_button->add_hotkey(t_key_event(k_hot_key_dismiss_creatures.c_str()[0]));
	rect = m_bitmaps->find("hide_potions_button")->get_rect();
	m_hide_potions_button = create_dialog_button("hide_potions", g_hide_potion_button.get(), this, rect.top_left());
	m_hide_potions_button->set_visible(m_potions_are_hidden);
	m_hide_potions_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::hide_potions));
	set_help(m_hide_potions_button, help, "undo_hide_potions");
	m_show_potions_button = create_dialog_button("show_potions", g_hide_potion_button.get(), this, rect.top_left());
	m_show_potions_button->set_visible(!m_potions_are_hidden);
	m_show_potions_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::hide_potions));
	set_help(m_show_potions_button, help, "hide_potions");
	m_spellbook_button = create_button("spellbook", NULL);
	set_help(m_spellbook_button, help, "spellbook");
	m_spellbook_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::spellbook_click));
	m_hero_windows.push_back(m_spellbook_button.get());
	m_spellbook_button->add_hotkey(t_key_event(k_hot_key_cast_spell.c_str()[0]));

	t_screen_point position(0, 0);

	position = m_bitmaps->find("move_army_up")->get_rect().top_left();
	m_move_up_button = new t_button(k_move_up_button.get(), position, this, "");
	m_move_up_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::move_up_clicked));
	set_help(m_move_up_button, help, "move_army_up");
	m_move_up_button->add_hotkey(t_key_event(k_key_up));
	m_move_tombstone_up_button = new t_button(k_move_tombstone_up_button.get(), position, this, "");
	m_move_tombstone_up_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::move_up_clicked));
	set_help(m_move_tombstone_up_button, help, "move_army_up");
	m_move_tombstone_up_button->add_hotkey(t_key_event(k_key_up));
	position = m_bitmaps->find("move_army_down")->get_rect().top_left();
	m_move_down_button = new t_button(k_move_down_button.get(), position, this, "");
	m_move_down_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::move_down_clicked));
	set_help(m_move_down_button, help, "move_army_down");
	m_move_down_button->add_hotkey(t_key_event(k_key_down));
	m_move_garrison_down_button = new t_button(k_move_garrison_down_button.get(), position, this, "");
	m_move_garrison_down_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::move_down_clicked));
	set_help(m_move_garrison_down_button, help, "move_army_down");
	m_move_garrison_down_button->add_hotkey(t_key_event(k_key_down));
	m_move_tombstone_down_button = new t_button(k_move_tombstone_down_button.get(), position, this, "");
	m_move_tombstone_down_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::move_down_clicked));
	set_help(m_move_tombstone_down_button, help, "move_army_down");
	m_move_tombstone_down_button->add_hotkey(t_key_event(k_key_down));
}

void t_army_dialog_base::formation_loose(t_button* button)
{
	if (button->is_pressed())
		m_selected_army->set_formation(k_formation_loose);
}

void t_army_dialog_base::formation_square(t_button* button)
{
	if (button->is_pressed())
		m_selected_army->set_formation(k_formation_square);
}

void t_army_dialog_base::formation_tight(t_button* button)
{
	if (button->is_pressed())
		m_selected_army->set_formation(k_formation_tight);
}

void t_army_dialog_base::divide_clicked(t_button* button)
{
	if (button->is_pressed())
	{
		m_creature_window->set_divide_mode(bound_handler(*this, &t_army_dialog_base::cancel_divide_mode));
		if (m_army_window != NULL)
			m_army_window->set_divide_mode(bound_handler(*this, &t_army_dialog_base::cancel_divide_mode));
	}
	else
		cancel_divide_mode();
}

void t_army_dialog_base::move_down_clicked(t_button* button)
{
	if (m_army != NULL)
	{
		assert(!is_restricted(false));

		t_adventure_map* map = m_frame->get_map();
		i32              player_number = map->get_local_player_number();
		bool             is_foreign = m_army->get_owner_number() != player_number;
		bool             is_graveyard = m_army->is_graveyard();

		m_army_window->merge(m_creature_window, !is_graveyard, !is_foreign && !is_graveyard, !is_foreign);
	}
}

void t_army_dialog_base::move_up_clicked(t_button* button)
{
	if (m_army != NULL)
	{
		assert(!is_restricted(true));

		t_adventure_map* map = m_frame->get_map();
		i32              player_number = map->get_local_player_number();
		bool             is_foreign = m_creatures->get_owner_number() != player_number;
		bool             is_graveyard = m_creatures->is_graveyard();

		m_creature_window->merge(m_army_window, !is_graveyard, !is_foreign && !is_graveyard, !is_foreign);
	}
}

void t_army_dialog_base::cancel_divide_mode()
{
	m_split_button->set_pressed(false);
	m_creature_window->cancel_divide_mode();
	if (m_army_window != NULL)
		m_army_window->cancel_divide_mode();
}

// The places of the backpack.
void t_army_dialog_base::create_artifact_icons()
{
	t_screen_rect rect;

	for (i32 i = 0; i < k_backpack_size; i++)
	{
		std::string name = format_string("backpack %i slot", i + 1);

		rect = m_bitmaps->find(name)->get_rect();
		m_backpack_windows[i] = new t_drag_artifact_source(rect, k_artifact_slot_none, this, this);
	}
}

// The places for the artifacts depend on the bitmap of the hero.
void t_army_dialog_base::create_hero_artifact_icons()
{
	t_screen_point  offset;
	t_screen_point  highlight_offset;
	t_screen_rect   highlight_rect;
	t_bitmap_layer* highlight = m_hero_inventory_bitmaps->find("artifact_highlight");
	t_artifact_slot slot;

	highlight_offset = highlight->get_rect().top_left() - m_hero_inventory_bitmaps->find("head")->get_rect().top_left();
	offset = to_client(m_hero_inventory->get_screen_rect().top_left());
	for (slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		t_screen_rect rect;
		std::string   name = get_keyword(slot);

		highlight_rect = m_hero_inventory_bitmaps->find(name)->get_rect() + offset;
		if (m_slot_highlights[slot] != NULL)
			m_slot_highlights[slot]->close();
		m_slot_highlights[slot] =
			new t_bitmap_layer_window(highlight, highlight_rect.top_left() + highlight_offset, this, false);
		m_slot_highlights[slot]->set_visible(false);
		rect = m_hero_inventory_bitmaps->find(name)->get_rect();
		if (m_artifact_windows[slot])
			m_artifact_windows[slot]->close();
		m_artifact_windows[slot] = new t_drag_artifact_source(rect, slot, this, m_hero_inventory);
	}
}

void t_army_dialog_base::create_skill_icons()
{
	t_screen_rect          rect;
	std::string            name;
	i32                    x[k_skill_columns];
	i32                    y[k_skill_rows];
	t_bitmap_layer_window* window;
	t_bitmap_layer*        layer;

	rect = m_bitmaps->find("skill_1")->get_rect();
	x[0] = rect.left;
	y[0] = rect.top;
	rect -= rect.top_left();
	i32 column;
	for (column = 1; column < k_skill_columns; column++)
	{
		name = format_string("skill_%i", column + 1);
		x[column] = m_bitmaps->find(name)->get_rect().left;
	}
	i32 row;
	for (row = 1; row < k_skill_rows; row++)
	{
		name = format_string("skill_row_%i", row + 1);
		y[row] = m_bitmaps->find(name)->get_rect().top;
	}
	for (row = 0; row < k_skill_rows; row++)
	{
		for (column = 0; column < k_skill_columns; column++)
		{
			t_screen_point point(x[column], y[row]);

			m_skill_icons[row][column] = new t_skill_icon(t_skill(), rect + point, this);
		}
	}
	layer = m_bitmaps->find("abilities_frame");
	window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	m_creature_windows.push_back(window);
	layer = m_bitmaps->find("skill_frame");
	window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	m_hero_windows.push_back(window);
}

static i32 const k_statistic_font_size = 14; // of the spell points and all that follows them

// The text windows for the name, the class and the statistics, black with a light grey shadow,
// each in the rectangle of its layer. Name and class are 16 high, the text of a creature 20 and
// the statistics 14; experience, morale and luck take the height of their rectangle as the size
// of the font. Class, spell points and experience show only for a hero, the creature's text
// only without one.
void t_army_dialog_base::create_text_boxes()
{
	t_screen_rect rect;
	t_pixel_24    color(0, 0, 0);
	t_pixel_24    shadow_color(200, 200, 200);

	rect = m_bitmaps->find("name_text")->get_rect();
	m_name_text = new t_text_window(get_font(16), rect, this, "", color);
	m_name_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("class_text")->get_rect();
	m_class_text = new t_text_window(get_font(16), rect, this, "", color);
	m_class_text->set_drop_shadow(true, shadow_color);
	m_hero_windows.push_back(m_class_text.get());
	rect = m_bitmaps->find("spell_points_text")->get_rect();
	m_spell_points_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_spell_points_text->set_drop_shadow(true, shadow_color);
	m_spell_points_text->set_center_horizontal();
	m_spell_points_text->set_center_vertical();
	m_hero_windows.push_back(m_spell_points_text.get());
	rect = m_bitmaps->find("damage_text")->get_rect();
	m_damage_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_damage_text->set_center_horizontal();
	m_damage_text->set_center_vertical();
	m_damage_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("hit_points_text")->get_rect();
	m_hit_points_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_hit_points_text->set_center_horizontal();
	m_hit_points_text->set_center_vertical();
	m_hit_points_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("move_text")->get_rect();
	m_movement_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_movement_text->set_center_horizontal();
	m_movement_text->set_center_vertical();
	m_movement_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("speed_text")->get_rect();
	m_speed_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_speed_text->set_center_horizontal();
	m_speed_text->set_center_vertical();
	m_speed_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("shots_text")->get_rect();
	m_shots_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_shots_text->set_center_horizontal();
	m_shots_text->set_center_vertical();
	m_shots_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("experience_text")->get_rect();
	m_experience_text = new t_text_window(get_font(rect.height()), rect, this, "", color);
	m_experience_text->set_center_horizontal();
	m_experience_text->set_center_vertical();
	m_experience_text->set_drop_shadow(true, shadow_color);
	m_hero_windows.push_back(m_experience_text.get());
	rect = m_bitmaps->find("melee_attack_text")->get_rect();
	m_melee_attack_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_melee_attack_text->set_center_horizontal();
	m_melee_attack_text->set_center_vertical();
	m_melee_attack_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("melee_defense_text")->get_rect();
	m_melee_defense_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_melee_defense_text->set_center_horizontal();
	m_melee_defense_text->set_center_vertical();
	m_melee_defense_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("ranged_attack_text")->get_rect();
	m_ranged_attack_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_ranged_attack_text->set_center_horizontal();
	m_ranged_attack_text->set_center_vertical();
	m_ranged_attack_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("ranged_defense_text")->get_rect();
	m_ranged_defense_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", color);
	m_ranged_defense_text->set_center_horizontal();
	m_ranged_defense_text->set_center_vertical();
	m_ranged_defense_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("creature_text")->get_rect();
	m_creature_text = new t_text_window(get_font(20), rect, this, "", color);
	m_creature_text->set_center_vertical();
	m_creature_text->set_drop_shadow(true, shadow_color);
	m_creature_windows.push_back(m_creature_text.get());
	rect = m_bitmaps->find("morale_text")->get_rect();
	m_morale_text = new t_text_window(get_font(rect.height()), rect, this, "", color);
	m_morale_text->set_center_horizontal();
	m_morale_text->set_center_vertical();
	m_morale_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("luck_text")->get_rect();
	m_luck_text = new t_text_window(get_font(rect.height()), rect, this, "", color);
	m_luck_text->set_center_horizontal();
	m_luck_text->set_center_vertical();
	m_luck_text->set_drop_shadow(true, shadow_color);
}

void t_army_dialog_base::close_click(t_button* button)
{
	close_creature_windows();
	close();
}

static t_cached_ptr<t_bitmap_group> get_inventory_bitmap(t_hero const* hero)
{
	static t_bitmap_group_cache bitmaps[k_town_type_count][2][2];
	static bool is_initialized = false;

	if (!is_initialized)
	{
		std::string name;

		for (t_town_type type = k_town_life; type < k_town_type_count; enum_incr(type))
		{
			for (i32 is_male = 0; is_male < 2; is_male++)
			{
				for (i32 is_magic = 0; is_magic < 2; is_magic++)
				{
					name = "dialog.army."
						   + get_type_keyword(type, is_male != 0, is_magic != 0);
					bitmaps[type][is_male][is_magic] = t_bitmap_group_cache(name);
				}
			}
		}
		is_initialized = true;
	}

	return bitmaps[hero->get_alignment()][hero->is_male()][hero->uses_spellcaster_model()].get();
}

t_external_string const k_text_infinity_abbreviation("infinity_abbreviation.misc");

void t_army_dialog_base::update_statistics()
{
	t_creature_array& army = *m_selected_army;
	t_creature_stack& stack = army[m_selected_slot];

	if (stack.get_number() == 0)
		return;

	t_hero const* hero = stack.get_hero();
	bool          is_ranged = stack.has_ability(k_ability_ranged);
	i32           low_damage = stack.get_damage_low();
	i32           high_damage = stack.get_damage_high();

	if (hero != NULL)
	{
		std::string      text;
		std::vector<i32> damage;

		m_spell_points_text->set_text(
			format_string("%i\n(%i)", hero->get_spell_points(), hero->get_maximum_spell_points()));

		i32 artifact_damage = get_artifact_damage(*hero, is_ranged, damage);

		low_damage += artifact_damage;
		high_damage += artifact_damage;
	}
	else
	{
		t_creature const* creature = stack.get_creature(); // Never read

		if (stack.get_maximum_spell_points() > 0)
		{
			m_spell_points_text->set_text(format_string("%i", stack.get_maximum_spell_points()));
			m_spell_points_text->set_visible(true);
			// Redundant: nothing hides the icon. Creatures without spells have it too, with no number.
			m_spell_points_icon->set_visible(true);
		}
	}
	if (low_damage < 1)
		low_damage = 1;
	if (high_damage < 1)
		high_damage = 1;
	m_damage_text->set_text(format_string("%i-%i", low_damage, high_damage));

	std::string text;

	if (stack.get_wounds() > 0)
		text = format_string("%i\n(%i)", stack.get_hit_points() - stack.get_wounds(), stack.get_hit_points());
	else
		text = format_string("%i", stack.get_hit_points());
	m_hit_points_text->set_text(text);

	i32 max_movement = army.get_max_movement(stack);
	i32 movement = army.get_movement(stack);

	m_movement_text->set_text(format_string("%i\n(%i)", movement / k_basic_terrain_cost, max_movement / k_basic_terrain_cost));
	m_speed_text->set_text(format_string("%i", stack.get_speed(army)));

	i32 shots = stack.get_shots();
	i32 morale = stack.get_morale(army);
	i32 luck = stack.get_luck(army);

	if (stack.has_ability(k_ability_unlimited_shots))
		m_shots_text->set_text(k_text_infinity_abbreviation);
	else if (stack.has_ability(k_ability_ranged))
		m_shots_text->set_text(format_string("%i", shots));
	else
		m_shots_text->set_text(k_text_not_applicable);
	m_morale_window->set_creature(&stack, m_selected_army);
	if (morale <= 0)
		text = format_string("%i", morale);
	else if (morale > 0)
		text = format_string("+%i", morale);
	m_morale_text->set_text(text);
	m_luck_window->set_creature(&stack);
	if (luck <= 0)
		text = format_string("%i", luck);
	else if (luck > 0)
		text = format_string("+%i", luck);
	m_luck_text->set_text(text);
	m_luck_window->set_value(luck);

	float melee_offense = stack.get_offense(false, army);

	text = format_string("%i", static_cast<i32>(melee_offense * 10.0f + 0.5f));
	m_melee_attack_text->set_text(text);

	float melee_defense = stack.get_defense(false, army);

	text = format_string("%i", static_cast<i32>(melee_defense * 10.0f + 0.5f));
	m_melee_defense_text->set_text(text);
	if (stack.has_ability(k_ability_ranged))
	{
		float ranged_offense = stack.get_offense(true, army);

		text = format_string("%i", static_cast<i32>(ranged_offense * 10.0f + 0.5f));
		m_ranged_attack_text->set_text(text);
	}
	else
		m_ranged_attack_text->set_text(k_text_not_applicable);

	float ranged_defense = stack.get_defense(true, army);

	text = format_string("%i", static_cast<i32>(ranged_defense * 10.0f + 0.5f));
	m_ranged_defense_text->set_text(text);
}

// Retail bug: the backpack of another hero is shown from its beginning, but the scrollbar stays
// where it was. If that was the lower end, its button leads no further down, and the rest of the
// backpack is out of reach until it has moved up once.
void t_army_dialog_base::select(t_creature_array_window* window, i32 slot)
{
	t_window_list::iterator it;
	t_creature_array*       army = window->get_army();

	if (army == NULL || slot < 0)
	{
		for (it = m_hero_windows.begin(); it != m_hero_windows.end(); it++)
			(*it)->set_visible(false);
		for (it = m_creature_windows.begin(); it != m_creature_windows.end(); it++)
			(*it)->set_visible(false);
		m_portrait_button->set_click_handler(NULL);
		m_portrait_button->reset_hotkeys();
		set_skill_icons(static_cast<t_hero const*>(NULL));
		m_formation_buttons.set_visible(false);
	}
	else
	{
		t_adventure_map*  map = m_frame->get_map();
		i32               player_number = map->get_local_player_number(); // Never read
		t_creature_stack& stack = (*army)[slot];

		if (stack.get_number() == 0)
			return;
		else
		{
#if HOMM4_FIX_BUGS
			// The scrollbar goes back to the top with the backpack.
			if (army != m_selected_army || slot != m_selected_slot)
			{
				m_backpack_offset = 0;
				m_backpack_scrollbar->set_position(0);
			}
#else
			if (army != m_selected_army || slot != m_selected_slot)
				m_backpack_offset = 0;
#endif
			m_selected_army = army;
			m_selected_slot = slot;
			m_selected_window = window;

			t_hero const* hero = stack.get_hero();

			for (it = m_hero_windows.begin(); it != m_hero_windows.end(); it++)
				(*it)->set_visible(hero != NULL);
			for (it = m_creature_windows.begin(); it != m_creature_windows.end(); it++)
				(*it)->set_visible(hero == NULL);
			if (hero != NULL)
			{
				std::string text;

				text = replace_keywords(k_text_hero_level, "%level", format_string("%i", hero->get_level()), "%class_name",
                            hero->get_class_name());
				m_class_text->set_text(text);
				m_class_text->set_right_click_text(hero->get_class_description());
				set_skill_icons(hero);
				m_name_text->set_text(stack.get_name(false));
				m_experience_text->set_text(abbreviate_number(hero->get_experience(), *m_experience_text->get_font(),
                                                  m_experience_text->get_width()));

				std::string help_text;

				i32 needed_experience = hero->get_experience_needed_for_next_level();

				if (needed_experience != 0)
					help_text = replace_keywords(get_element_help("shared", "show_experience"), "%amount",
                                  format_string("%d", hero->get_experience_needed_for_next_level()));
				else
					help_text = get_element_help("shared", "show_experience_full");
				m_experience_icon->set_right_click_text(help_text);
				m_hero_inventory_bitmaps = get_inventory_bitmap(hero);
				m_hero_inventory->set_bitmap(m_hero_inventory_bitmaps->find("background"), false);
				m_hero_inventory->update_size();
				m_portrait_button->set_click_handler(bound_handler(*this, &t_army_dialog_base::biography_click));
				m_portrait_button->set_right_click_text(hero->get_biography());
				create_hero_artifact_icons();
				m_portrait_button->add_hotkey(t_key_event(k_hot_key_biography.c_str()[0]));
			}
			else
			{
				t_creature const* creature = stack.get_creature();

				set_skill_icons(creature->get_creature_type());
				m_name_text->set_text(format_string("%i ", stack.get_number()) + stack.get_name(false));
				m_creature_text->set_text(creature->get_traits().help_text);
				m_combat_model_window->set(creature->get_creature_type());
				m_experience_icon->set_right_click_text(get_element_help("shared", "creature_experience"));
				if (stack.can_cast_spells())
					m_spellbook_button->set_visible(true);
				m_portrait_button->set_click_handler(NULL);
				m_portrait_button->set_right_click_text(creature->get_traits().short_help_text);
				m_portrait_button->reset_hotkeys();
			}
			if (m_dismiss_button.get() != NULL)
				m_dismiss_button->enable(!is_restricted(m_selected_army));
			m_formation_buttons.set_visible(true);
			m_formation_buttons.select(m_selected_army->get_formation());
			m_formation_buttons.enable(!is_restricted(m_selected_army));
			m_formation_buttons.enable(m_selected_army->get_formation(), true);
			m_portrait_window->set_bitmap(stack.get_portrait(k_large_portrait_size, false), false);
			m_portrait_window->set_help_balloon_text(stack.get_name(false));
			set_artifact_icons(stack);
			update_statistics();
		}
	}
}

static t_external_string const k_nobility_string_no_town("nobility_string_no_town.misc");
static t_external_string const k_nobility_string_ruling("nobility_string_ruling.misc");
static t_external_string const k_nobility_string_overruled("nobility_string_overruled.misc");

// Every primary skill gets a row of its own, with its secondary skills behind it.
void t_army_dialog_base::set_skill_icons(t_hero const* hero)
{
	i32          columns[k_skill_rows];
	i32          rows[k_primary_skill_count];
	i32          row;
	i32          column;
	t_skill_type type;

	memset(columns, 0, sizeof(columns));
	for (type = t_skill_type(0); type < k_primary_skill_count; enum_incr(type))
		rows[type] = -1;
	if (hero != NULL)
	{
		i32 row_count = 0;

		for (type = t_skill_type(0); type < k_skill_type_count; enum_incr(type))
		{
			t_skill_mastery mastery = hero->get_skill(type);

			if (mastery == k_mastery_none)
				continue;

			t_skill_type primary = get_primary_skill(type);

			if (rows[primary] == -1)
			{
				if (row_count == k_skill_rows)
					continue;
				columns[row_count] = 0;
				rows[primary] = row_count++;
			}
			row = rows[primary];
			column = columns[row]++;
			if (column >= k_skill_columns)
				continue;
			m_skill_icons[row][column]->set_skill(t_skill(type, mastery));
			if (type == k_skill_nobility)
			{
				std::string             text;
				t_hero_keyword_replacer replacer;

				replacer.add_hero(hero);

				t_counted_ptr<t_abstract_town> town = hero->get_nobility_town();

				if (town.get() == NULL)
					text = k_nobility_string_no_town;
				else
				{
					replacer.add_keyword("%town_name", town->get_name());

					t_hero* best_hero = town->get_best_nobility_hero();

					if (best_hero == NULL)
						text = k_nobility_string_no_town;
					else if (best_hero == hero)
						text = k_nobility_string_ruling;
					else
					{
						replacer.add_keyword("%other_hero", best_hero->get_name(false));
						text = k_nobility_string_overruled;
					}
				}
				text = ::get_help_text(t_skill(type, mastery)) + replacer(text);
				m_skill_icons[row][column]->set_custom_popup_text(text);
			}
			else
				m_skill_icons[row][column]->clear_custom_popup_text();
			m_skill_icons[row][column]->set_visible(true);
		}
	}
	for (row = 0; row < k_skill_rows; row++)
	{
		for (column = columns[row]; column < k_skill_columns; column++)
		{
			m_skill_icons[row][column]->set_visible(false);
			m_skill_icons[row][column]->clear_custom_popup_text();
		}
	}
}

void t_army_dialog_base::set_artifact_icons(t_creature_stack& stack)
{
	i32                                   i;
	i32                                   index;
	t_hero*                               hero = stack.get_hero();
	i32                                   artifact_count = 0; // Never read
	t_artifact_slot                       slot;
	t_stack_with_backpack&                backpack = dynamic_cast<t_stack_with_backpack&>(stack);
	std::vector<t_sorted_artifacts_index> artifacts;

	if (m_potions_are_hidden)
	{
		for (i = 0; i < backpack.get_backpack_count(); i++)
		{
			if (!backpack.get_backpack_slot(i).is_potion())
			{
				t_sorted_artifacts_index entry;

				entry.artifact = backpack.get_backpack_slot(i);
				entry.index = i;
				artifacts.push_back(entry);
			}
		}
		for (i = 0; i < backpack.get_backpack_count(); i++)
		{
			if (backpack.get_backpack_slot(i).is_potion())
			{
				t_sorted_artifacts_index entry;

				entry.artifact = backpack.get_backpack_slot(i);
				entry.index = i;
				artifacts.push_back(entry);
			}
		}
	}
	for (i = 0; i < k_backpack_size; i++)
	{
		index = m_backpack_offset + i;
		if (index >= backpack.get_backpack_count())
			m_backpack_windows[i]->set(t_artifact(), &stack, index);
		else if (!m_potions_are_hidden)
			m_backpack_windows[i]->set(backpack.get_backpack_slot(index), &stack, index);
		else if (!backpack.get_backpack_slot(index).is_potion())
		{
			m_backpack_windows[i]->set(artifacts[index].artifact, &stack, artifacts[index].index);
			artifact_count++;
		}
	}
	if (m_potions_are_hidden)
	{
		for (i = 0; i < k_backpack_size; i++)
		{
			index = m_backpack_offset + i;
			if (index >= backpack.get_backpack_count())
				m_backpack_windows[i]->set(t_artifact(), &stack, index);
			else if (backpack.get_backpack_slot(index).is_potion())
			{
				m_backpack_windows[i]->set(artifacts[index].artifact, &stack, artifacts[index].index);
				artifact_count++;
			}
		}
	}

	i32 count = backpack.get_backpack_count();

	if (count > k_backpack_size)
	{
		m_backpack_scrollbar->set_visible(true);
		m_backpack_scrollbar->set_limits(0, (count - k_backpack_size + 1) / 2);
	}
	else
	{
		m_backpack_offset = 0;
#if HOMM4_FIX_BUGS
		m_backpack_scrollbar->set_position(0);
#endif
		m_backpack_scrollbar->set_visible(false);
	}
	if (hero != NULL)
	{
		for (slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
			m_artifact_windows[slot]->set(hero->get_artifact(slot), hero, k_not_in_backpack);
	}
	highlight_artifact_slots();
}

void t_army_dialog_base::artifact_accepted(t_drag_artifact_source* source, t_window* window)
{
}

void t_army_dialog_base::set_skill_icons(t_creature_type type)
{
	t_creature_traits const& traits = get_traits(type);
	i32                      row = 0;
	i32                      column = 0;

	for (i32 i = 0; i < traits.ability_list.size(); i++)
	{
		m_skill_icons[row][column]->set_ability(traits.ability_list[i]);
		m_skill_icons[row][column]->set_visible(true);
		m_skill_icons[row][column]->clear_custom_popup_text();
		if (++column == k_skill_columns)
		{
			column = 0;
			row++;
		}
	}
	while (row < k_skill_rows)
	{
		m_skill_icons[row][column]->set_visible(false);
		m_skill_icons[row][column]->clear_custom_popup_text();
		if (++column == k_skill_columns)
		{
			column = 0;
			row++;
		}
	}
}

void t_army_dialog_base::close_creature_windows()
{
	m_creature_window->close();
	m_ring_background->close();
	m_split_button->close();
	if (m_army_window != NULL)
		m_army_window->close();
	m_creature_window = NULL;
	m_army_window = NULL;
	m_army = NULL;
}

void t_army_dialog_base::biography_click(t_button* button)
{
	assert(m_selected_army != NULL);

	t_hero* hero = (*m_selected_army)[m_selected_slot].get_hero();

	if (hero != NULL)
		ok_dialog(hero->get_biography(), true, "", true);
}

bool t_army_dialog_base::menu_click(i32 command)
{
	if (m_selected_army == NULL)
		return false;
	if (m_selected_slot < 0)
		return false;
	if (m_frame->get_map()->is_network())
		return false;

	t_artifact artifact;

	if (create_artifact_cheat(command, artifact))
	{
		t_creature_stack& stack = (*m_selected_army)[m_selected_slot];

		stack.add(artifact, true);
		set_artifact_icons(stack);
		return true;
	}
	return false;
}

void t_army_dialog_base::accept_artifact_drag(t_drag_artifact* drag, t_drag_artifact_source* window)
{
	if (!can_accept(drag, window))
		return;

	t_artifact        artifact = drag->get_artifact();
	t_artifact_slot   slot = window->get_slot();
	t_creature_stack* stack = window->get_stack();

	if (slot != k_artifact_slot_none)
	{
		t_hero*    hero = stack->get_hero();
		t_artifact old_artifact = hero->remove(slot);

		if (old_artifact.get_icon() == k_artifact_none && slot == k_artifact_slot_left_hand)
		{
			t_artifact_type other = hero->get_artifact(k_artifact_slot_right_hand).get_icon();

			if (other != k_artifact_none && get_slot(other) == k_artifact_slot_both_hands)
				old_artifact = hero->remove(k_artifact_slot_right_hand);
		}
		if (get_slot(artifact.get_icon()) == k_artifact_slot_both_hands)
		{
			if (old_artifact.get_icon() != k_artifact_none)
				drag->get_source()->restore(old_artifact);
			old_artifact = hero->remove(k_artifact_slot_left_hand);
		}
		if (hero->equip(artifact, slot))
		{
			if (artifact.get_icon() == k_artifact_parchment)
			{
				std::string message;

				if (use_parchment(*hero, artifact, &message))
					hero->remove(slot);
				show_popup_text(message, get_mouse_screen_position());
			}
		}
		else
			hero->add(artifact, true);
		if (old_artifact.get_icon() != k_artifact_none)
			drag->get_source()->restore(old_artifact);
	}
	else
		stack->add_to_backpack(artifact, window->get_backpack_slot());
	update_statistics();
	drag->accepted(this);
}

void t_army_dialog_base::begin_artifact_drag(t_drag_artifact_source* window)
{
	t_artifact        artifact;
	t_artifact_slot   slot = window->get_slot();
	t_creature_stack* stack = window->get_stack();

	t_creature_array* army = get_selected_army();

	assert(army != NULL);
	if (army != NULL && is_restricted(army))
		return;
	if (slot == k_artifact_slot_none)
		artifact = stack->remove_backpack(window->get_backpack_slot());
	else
		artifact = stack->get_hero()->remove(slot);
	update_artifacts();

	t_drag_artifact* drag = new t_drag_artifact(artifact, window);

	begin_drag(drag);
	highlight_artifact_slots();
}

void t_army_dialog_base::highlight_artifact_slots()
{
	t_drag_artifact*       drag = dynamic_cast<t_drag_artifact*>(get_drag_object());
	t_stack_with_backpack* stack = get_selected_stack();
	t_hero*                hero = NULL;

	if (stack != NULL)
		hero = stack->get_hero();
	if (drag != NULL && hero != NULL)
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
			m_slot_highlights[slot]->set_visible(can_accept(drag, m_artifact_windows[slot]));
	}
	else
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			if (m_slot_highlights[slot].get() != NULL)
				m_slot_highlights[slot]->set_visible(false);
		}
	}
}

// Nothing may be taken from a hero that belongs to another player, so an artifact goes
// only to a free place there.
bool t_army_dialog_base::can_accept(t_drag_artifact* drag, t_drag_artifact_source* window) const
{
	if (window == NULL)
		return false;

	t_artifact_slot slot = window->get_slot();

	if (slot == k_artifact_slot_none)
		return true;

	t_hero*         hero = window->get_stack()->get_hero();
	t_artifact&     artifact = drag->get_artifact();
	t_artifact_slot artifact_slot = get_slot(artifact.get_icon());

	t_creature_array* army = get_selected_army();

	assert(army != NULL);
	if (army != NULL && is_restricted(army))
	{
		if (hero->get_artifact(slot).get_icon() != k_artifact_none)
			return false;
		if (artifact_slot == k_artifact_slot_both_hands)
		{
			if (hero->get_artifact(k_artifact_slot_right_hand).get_icon() != k_artifact_none
       || hero->get_artifact(k_artifact_slot_left_hand).get_icon() != k_artifact_none)
				return false;
		}
		else if (slot == k_artifact_slot_left_hand)
		{
			t_artifact_type other = hero->get_artifact(k_artifact_slot_right_hand).get_icon();

			if (other != k_artifact_none && get_slot(other) == k_artifact_slot_both_hands)
				return false;
		}
	}
	if (artifact_slot < k_artifact_slot_hero_count)
		return artifact_slot == slot;
	switch (artifact_slot)
	{
	case k_artifact_slot_both_hands:
		if (slot != k_artifact_slot_right_hand)
			return false;
		break;
	case k_artifact_slot_backpack:
	case k_artifact_slot_potion:
		return false;
	case k_artifact_slot_miscellaneous:
		if (slot < k_artifact_slot_misc_1 || slot > k_artifact_slot_misc_4)
			return false;
		break;
	case k_artifact_slot_ring:
		if (slot != k_artifact_slot_left_ring && slot != k_artifact_slot_right_ring)
			return false;
		break;
	}
	return true;
}

void t_army_dialog_base::restore(t_drag_artifact_source* window)
{
	t_artifact        artifact = window->get_artifact();
	t_artifact_slot   slot = window->get_slot();
	t_creature_stack* stack = window->get_stack();

	if (slot != k_artifact_slot_none)
	{
		t_hero* hero = stack->get_hero();

		if (!hero->equip(artifact, slot))
			hero->add(artifact, true);
	}
	else
		stack->add_to_backpack(artifact, window->get_backpack_slot());
}

t_stack_with_backpack* t_army_dialog_base::get_selected_stack()
{
	if (m_selected_army == NULL)
		return NULL;
	if (m_selected_slot < 0)
		return NULL;
	return dynamic_cast<t_stack_with_backpack*>(&(*m_selected_army)[m_selected_slot]);
}

void t_army_dialog_base::scrollbar_move(t_scrollbar* scrollbar, i32 position)
{
	t_stack_with_backpack* stack = get_selected_stack();

	if (stack == NULL)
		return;
	m_backpack_offset = position * 2;
	update_artifacts();
}

// Retail bug: only the arrow keys set m_is_army_active. After a click in the other row, or if the
// dialog opened with a creature of the army, the first arrow key goes on in the wrong row, and
// behind its first creature.
//
// Retail bug: a row without creatures is not passed over. A single army has an empty one below it,
// so at its last creature the key selects nothing, and the page goes blank until the key is pressed
// again.
//
// Retail bug: the keys work while a creature hangs on the mouse. If the space key, or the key of a
// button that moves the creatures, fills the place that it came from, it is lost when it is dropped
// where it cannot stay.
#if HOMM4_FIX_BUGS
static bool has_creatures(t_creature_array_window* window)
{
	return window != 0 && window->get_army() != 0 && !window->get_army()->empty();
}
#endif

bool t_army_dialog_base::key_down(t_key_event event)
{
#if HOMM4_FIX_BUGS
	// While a creature or an artifact hangs on the mouse the window takes no key, as its buttons
	// take no click. The place that the thing came from stays free for it.
	if (get_drag_object() != 0)
		return true;
#endif
	if (event.check_key_event(' '))
	{
		t_adventure_map* map = m_frame->get_map();
		i32              player_number = map->get_local_player_number(); // Never read

		if (m_creature_window && m_creature_window->get_army() && m_army_window && m_army_window->get_army()
      && !is_restricted(false) && !is_restricted(true))
			m_creature_window->swap(m_army_window);
		return true;
	}
	if (event.code == k_key_right || event.code == k_keypad_6)
	{
		if (g_game_keys[k_game_key_right])
		{
#if HOMM4_FIX_BUGS
			// The row that holds the selection is the active one, whoever chose it, and a row
			// without creatures is passed over.
			m_is_army_active = m_army_window != 0 && m_army_window->get_selected_slot() >= 0;
			if (m_is_army_active)
			{
				if (m_army_window->select_next() && has_creatures(m_creature_window.get()))
				{
					m_is_army_active = false;
					m_creature_window->select_first_valid(0, false);
				}
			}
			else if (m_creature_window->select_next() && has_creatures(m_army_window.get()))
			{
				m_is_army_active = true;
				m_army_window->select_first_valid(0, false);
			}
#else
			if (m_is_army_active && m_army_window != NULL)
			{
				if (m_army_window->select_next())
				{
					m_is_army_active = false;
					m_creature_window->select_first_valid(0, false);
				}
			}
			else if (m_creature_window->select_next() && m_army_window != NULL)
			{
				m_is_army_active = true;
				m_army_window->select_first_valid(0, false);
			}
#endif
		}
		return true;
	}
	if (event.code == k_key_left || event.code == k_keypad_4)
	{
		if (g_game_keys[k_game_key_left])
		{
#if HOMM4_FIX_BUGS
			m_is_army_active = m_army_window != 0 && m_army_window->get_selected_slot() >= 0;
			if (m_is_army_active)
			{
				if (m_army_window->select_prev() && has_creatures(m_creature_window.get()))
				{
					m_is_army_active = false;
					m_creature_window->select_first_valid(t_creature_array::k_size - 1, true);
				}
			}
			else if (m_creature_window->select_prev() && has_creatures(m_army_window.get()))
			{
				m_is_army_active = true;
				m_army_window->select_first_valid(t_creature_array::k_size - 1, true);
			}
#else
			if (m_is_army_active && m_army_window != NULL)
			{
				if (m_army_window->select_prev())
				{
					m_is_army_active = false;
					m_creature_window->select_first_valid(t_creature_array::k_size - 1, true);
				}
			}
			else if (m_creature_window->select_prev() && m_army_window != NULL)
			{
				m_is_army_active = true;
				m_army_window->select_first_valid(t_creature_array::k_size - 1, true);
			}
#endif
		}
		return true;
	}
	return t_window::key_down(event);
}

void t_army_dialog_base::update_artifacts()
{
	if (m_selected_army == NULL)
		return;

	t_creature_stack& stack = (*m_selected_army)[m_selected_slot];

	if (stack.get_number() == 0)
		return;
	set_artifact_icons(stack);
	update_statistics();
}

void t_army_dialog_base::handle_selected_stack_removal()
{
	assert(m_selected_army != NULL);
	assert(m_selected_slot >= 0);
	assert((*m_selected_army)[m_selected_slot].get_number() == 0);
	m_selected_window->update();
	m_selected_window->select_first();
	if (m_selected_army->empty())
	{
		if (m_army_window && m_selected_window == m_creature_window)
		{
			m_army_window->select_first();
			m_army_window->update();
		}
		else
		{
			m_creature_window->select_first();
			m_creature_window->update();
		}
	}
	if (m_creatures->empty() && (m_army == NULL || m_army->empty()))
	{
		close_creature_windows();
		close();
	}
}

void t_army_dialog_base::hide_potions(t_button* button)
{
	m_potions_are_hidden = !m_potions_are_hidden;
	m_hide_potions_button->set_visible(m_potions_are_hidden);
	m_show_potions_button->set_visible(!m_potions_are_hidden);
	update_artifacts();
}

static t_external_string const k_text_dismiss_creature("dismiss_creature.misc");

// Retail bug: the button is hidden while a hero is selected, but a hidden button still hears its
// key. So the key dismisses the hero, after the question about "these creatures".
void t_army_dialog_base::dismiss_creature(t_button* button)
{
#if HOMM4_FIX_BUGS
	if (button != 0 && !button->is_visible())
		return;
#endif
	if (!yes_no_dialog(k_text_dismiss_creature, true, false))
		return;

	t_adventure_map*  map = m_frame->get_map();
	t_creature_stack& stack = (*m_selected_army)[m_selected_slot];
	t_artifact_list   artifacts;

	stack.redistribute_artifacts(*m_selected_army, artifacts);
	m_selected_army->clear(m_selected_slot);

	if (!artifacts.empty())
	{
		t_counted_ptr<t_adv_artifact_pile> pile;
		t_adv_map_point                    point;

		get_artifact_pile_position(point, pile);
		if (pile == NULL)
		{
			pile = new t_adv_artifact_pile(map->is_ocean(point));
			pile->place(*map, point);
		}
		pile->add_artifacts(artifacts, m_selected_army->get_owner(), NULL);
	}
	handle_selected_stack_removal();
}

bool t_army_dialog_base::cast_spell(t_spellbook_window_data const& data) const
{
	assert(get_selected_army() != NULL);
	assert(get_selected_slot() >= 0);
	if (is_restricted(get_selected_army()))
		return false;
	return m_frame->cast_adventure_spell(*get_selected_army(), get_selected_slot(), data, NULL);
}

void t_army_dialog_base::spellbook_click(t_button* button)
{
	if (m_selected_army == NULL)
		return;
	assert(m_selected_slot >= 0);

	t_creature_stack& stack = (*m_selected_army)[m_selected_slot];

	if (stack.get_number() == 0 || !stack.can_cast_spells())
		return;

	t_counted_ptr<t_spellbook_window> window;
	t_cached_grail_data_source        grail_data(m_selected_army->get_grail_data());

	window = new t_spellbook_window(&stack, get_parent(), m_frame, grail_data, t_spellbook_window::k_open_all_spells);
	if (window->run_modal() == t_spellbook_window::k_result_close)
		return;
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (cast_spell(window->get_selected_spell()))
	{
		t_spell spell = window->get_selected_spell().spell;

		// Town Gate takes the army away, and Mire asks for an army on the map.
		if (spell != k_spell_town_gate && spell != k_spell_mire)
		{
			if ((*m_selected_army)[m_selected_slot].get_number() == 0)
				handle_selected_stack_removal();
			else
			{
				update_artifacts();
				m_selected_window->update();
			}
		}
		else
		{
			close_creature_windows();
			close();
		}
	}
}

bool t_army_dialog_base::is_restricted(bool army) const
{
	if (!m_frame->can_act())
		return true;

	t_adventure_map* map = m_frame->get_map();
	i32              player_number = map->get_local_player_number();

	if (army)
		return m_army != NULL && m_army->get_owner_number() != player_number;
	return m_creatures != NULL && m_creatures->get_owner_number() != player_number;
}

bool t_army_dialog_base::is_restricted(t_creature_array const* creatures) const
{
	return is_restricted(creatures == m_army);
}

void t_army_dialog_base::close_dialog()
{
	if (is_open())
		close_click(NULL);
}

bool t_army_dialog_base::check_for_allied()
{
	t_adventure_map* map = m_frame->get_map();
	i32              player_number = map->get_local_player_number(); // Unused

	if (is_restricted(true) || is_restricted(false))
	{
		if (m_army_window)
			setup_foreign_creature_array_window_controls(*map, m_army_window);
		if (m_creature_window)
			setup_foreign_creature_array_window_controls(*map, m_creature_window);

		bool can_move_up = !is_restricted(true);

		if (m_move_up_button != NULL)
			m_move_up_button->enable(can_move_up);
		if (m_move_tombstone_up_button != NULL)
			m_move_tombstone_up_button->enable(can_move_up);

		bool can_move_down = !is_restricted(false);

		if (m_move_down_button != NULL)
			m_move_down_button->enable(can_move_down);
		if (m_move_tombstone_down_button != NULL)
			m_move_tombstone_down_button->enable(can_move_down);
		if (m_move_garrison_down_button != NULL)
			m_move_garrison_down_button->enable(can_move_down);
		return true;
	}
	if (m_army_window)
		clear_foreign_creature_array_window_controls(m_army_window);
	if (m_creature_window)
		clear_foreign_creature_array_window_controls(m_creature_window);
	if (m_move_up_button != NULL)
		m_move_up_button->enable(true);
	if (m_move_tombstone_up_button != NULL)
		m_move_tombstone_up_button->enable(true);
	if (m_move_down_button != NULL)
		m_move_down_button->enable(true);
	if (m_move_tombstone_down_button != NULL)
		m_move_tombstone_down_button->enable(true);
	if (m_move_garrison_down_button != NULL)
		m_move_garrison_down_button->enable(true);
	return false;
}

void t_army_dialog_base::select_leader()
{
	if (m_creatures->empty() && m_army_window != NULL)
		m_army_window->select_leader();
	else
		m_creature_window->select_leader();
}

t_army_dialog_town::t_army_dialog_town(t_creature_array* creatures, t_army* army, t_adventure_frame* frame,
                                       t_creature_array* selected, t_town* town, i32 slot)
	: t_army_dialog_base(creatures, army, frame, slot)
{
	m_town = town;
	create_buttons();
	create_creature_windows();
	create_icons();
	create_text_boxes();
	check_for_allied();
	if (slot < 0)
		select_leader();
	else if (creatures == selected)
		m_creature_window->select_creature(slot);
	else
		m_army_window->select_creature(slot);
}

void t_army_dialog_town::get_artifact_pile_position(t_adv_map_point&                    point,
                                                    t_counted_ptr<t_adv_artifact_pile>& pile)
{
	t_adventure_map* map = m_town->get_map();

	if (m_selected_army == m_army && m_army->is_on_map())
	{
		point = m_army->get_position();
		t_adv_artifact_pile::is_good_creation_point(point, pile, map);
		return;
	}
	t_adv_artifact_pile::scan_for_good_creation_point(*m_town, *m_town, point, pile);
}

void t_army_dialog_base::on_armies_changed()
{
	if (is_open())
	{
		if (m_army_window != NULL)
			m_army_window->update();
		if (m_creature_window != NULL)
			m_creature_window->update();
	}
}

void t_army_dialog_town::on_towns_changed()
{
	if (is_open())
	{
		if (m_army_window != NULL)
			m_army_window->update();
		if (m_creature_window != NULL)
			m_creature_window->update();
	}
}
