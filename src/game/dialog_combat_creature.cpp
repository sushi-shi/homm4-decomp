#include "precompiled.h"

#include <string>
#include <vector>

#include "army_dialog_base.h"
#include "army_info_window.h"
#include "battlefield.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_cache_window.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "combat_creature.h"
#include "creature.h"
#include "creature_stack.h"
#include "creature_traits.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "dialog_combat_creature.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "hero.h"
#include "interface_help.h"
#include "key_code.h"
#include "luck_icon_window.h"
#include "morale_icon_window.h"
#include "portrait_size.h"
#include "replace_keywords.h"
#include "scrollbar.h"
#include "spell_icon_window.h"
#include "spell_properties.h"
#include "standard_fonts.h"
#include "town_prison_window.h"
#include "town_properties.h"

DATA_AT(0x00ab8e20)
static t_bitmap_group_cache const k_bitmaps("dialog.combat.creature");
// Dead in retail (never used): the words that once stood beside the numbers.
DATA_AT(0x00ab8e08)
static t_external_string const k_text_melee("melee.dialog");
DATA_AT(0x00ab8df0)
static t_external_string const k_text_ranged("Ranged.dialog");
DATA_AT(0x00ab8dd8)
static t_external_string const k_text_wounds("Wounds.dialog");
DATA_AT(0x00ab8dc0)
static t_external_string const k_text_melee_defense("melee_defense.dialog");
DATA_AT(0x00ab8da8)
static t_external_string const k_text_ranged_defense("Ranged_defense.dialog");

VA(0x006a2940, 0x982)
t_dialog_combat_creature::t_dialog_combat_creature(t_combat_creature const* creature, t_counted_ptr<t_battlefield> battlefield,
                                                   t_screen_point const& point, t_window* parent, t_screen_rect const& area)
	: t_popup_window(k_invisible, parent), m_battlefield(battlefield)
{
	t_screen_rect rect;

	m_bitmaps = k_bitmaps.get();
	rect = m_bitmaps->get_rect();

	int x = (area.right - rect.right) / 3;
	int y = (area.bottom - rect.bottom) / 2;

	rect += t_screen_point(x, y);
	init(rect);
	m_background = create_bitmap("background");
	m_origin = m_bitmaps->find("background")->get_rect().top_left();
	create_bitmap("top");
	create_bitmap("left");
	create_bitmap("right");
	create_bitmap("bottom");

	t_cached_ptr<t_bitmap_layer> portrait;
	t_bitmap_layer*              layer;
	t_window*                    window; // the parent keeps each of them

	rect = m_bitmaps->find("portrait")->get_rect() - m_origin;
	portrait = creature->get_portrait(k_large_portrait_size, false);
	window = new t_bitmap_layer_cache_window(portrait, rect.top_left(), m_background, true);
	layer = m_bitmaps->find("portrait_ring");
	window = new t_bitmap_layer_window(layer, -m_origin, m_background);
	create_stats_icons();
	create_stats_text(creature);
	create_spells(creature);

	t_help_block const& help = get_help_block("shared");

	rect = m_bitmaps->find("ok_button")->get_rect() - m_origin;

	t_button*              button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	t_handler_1<t_button*> handler;

	handler = bound_handler(*this, &t_dialog_combat_creature::close_click);
	button->set_click_handler(handler);
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));
}

// The fixed pictures of the creature sheet in combat: one icon for each value, each with a copy
// of the one value background that the layout draws beside the shots icon, moved to that icon.
// Morale and luck have windows instead of pictures, the curse and bless icons get no value
// background, and the skill icons are 52 pixels square at the "skill_N" places.
//
// Retail bug: nobody ever tells the two windows whose morale and luck they are to show. So both
// icons and their texts always say "neutral", whatever the numbers beside them are. The window of
// an army gives its two the values (t_army_info_window).
VA(0x006a3490, 0x1bcd)
void t_dialog_combat_creature::create_stats_icons()
{
	t_screen_rect         rect;
	t_screen_point        position(0, 0);
	t_screen_point        origin(0, 0);
	t_screen_point        offset(0, 0);
	t_help_block const&   shared_help = get_help_block("shared");
	t_help_block const&   army_help = get_help_block("army_screen");
	t_help_block const&   creature_help = get_help_block("combat_creature");
	t_bitmap_layer const* value_background = m_bitmaps->find("value_background");
	t_bitmap_layer*       layer = m_bitmaps->find("shots");
	t_window*             window;

	offset = -layer->get_rect().top_left();
	layer = m_bitmaps->find("damage");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, shared_help, "damage");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("melee_attack");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, army_help, "melee_attack");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("melee_defense");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, army_help, "melee_defense");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("hit_points");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, shared_help, "hit_points");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("hits_left");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, shared_help, "hits_left");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	rect = m_bitmaps->find("morale")->get_rect();
	position = rect.top_left();
	m_morale_icon = new t_morale_icon_window(rect, this);
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	rect = m_bitmaps->find("luck")->get_rect();
	position = rect.top_left();
	m_luck_icon = new t_luck_icon_window(rect, this);
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("ranged_attack");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, army_help, "ranged_attack");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("ranged_defense");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, army_help, "ranged_defense");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("shots");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, shared_help, "shots");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("spell_points");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, shared_help, "spell_points");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("movement");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, shared_help, "movement");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("speed");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, shared_help, "speed");
	window = new t_bitmap_layer_window(value_background, position + offset, this);
	layer = m_bitmaps->find("curse_icon");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, creature_help, "cursed_spells");
	layer = m_bitmaps->find("bless_icon");
	position = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, creature_help, "blessed_spells");
	for (int i = 0; i < k_skill_count; i++)
	{
		rect = t_screen_rect(0, 0, k_skill_icon_size, k_skill_icon_size);
		position = m_bitmaps->find(format_string("skill_%i", i + 1))->get_rect().top_left();
		rect += position;
		rect += origin;
		m_skill_icons[i] = new t_skill_icon(rect, this);
	}
	layer = m_bitmaps->find("abilities_frame");
	window = new t_bitmap_layer_window(layer, origin, this);
}

VA(0x006a5060, 0x16e1)
void t_dialog_combat_creature::create_stats_text(t_combat_creature const* creature)
{
	std::string       text;
	t_creature_stack* stack = creature->get_creature_stack();
	int               i;

	text = capitalize_words(creature->get_name(false));

	t_hero const* hero = creature->get_hero();

	if (hero != NULL)
	{
		create_text_window("name", text, 0, k_justify_center, "");
		text = replace_keywords(k_text_class_level, "%level", format_string("%i", hero->get_level()));
		create_text_window("level", text, 0, k_justify_center, "");
		text = hero->get_class_name();

		std::string description = hero->get_class_description();

		create_text_window("class", text, 0, k_justify_center, description);
	}
	else
	{
		text = format_string("%i ", creature->get_number()) + text;
		create_text_window("name", text, 0, k_justify_center, "");
		text = get_alignment_name(creature->get_alignment());
		create_text_window("alignment", text, 0, k_justify_center, "");
	}

	int base_hit_points = stack->get_hit_points();
	int hit_points = creature->get_hit_points();

	if (creature->is_active(k_spell_celestial_armor))
		hit_points += creature->get_effect_power(k_spell_celestial_armor);
	if (creature->is_active(k_spell_life_drain))
		hit_points += creature->get_effect_power(k_spell_life_drain);

	int percentage = (hit_points - base_hit_points) * 100 / base_hit_points;

	text = format_string("%i", hit_points);
	if (percentage != 0)
		text += format_string(" (%+i%%)", percentage);
	create_text_window("hit_points_value", text, 0, k_justify_center, "");
	text = format_string("%i", creature->get_remaining_hitpoints());
	create_text_window("wounds_value", text, 0, k_justify_center, "");

	float melee_attack = creature->get_offense(false);
	float ranged_attack = creature->get_offense(true);
	int   low_damage = creature->get_damage_low();
	int   high_damage = creature->get_damage_high();
	int   bonus = 0;

	if (creature->is_active(k_spell_firebreathing))
		bonus = creature->get_effect_power(k_spell_firebreathing);
	text = format_string("%i", static_cast<int>(melee_attack * 10.0f + 0.5f));
	if (bonus != 0)
		text += format_string(" (%+i)", bonus);
	create_text_window("melee_attack_value", text, 0, k_justify_center, "");
	if (low_damage < 1)
		low_damage = 1;
	if (high_damage < 1)
		high_damage = 1;
	text = format_string("%i-%i", low_damage, high_damage);
	create_text_window("damage_value", text, 16, k_justify_center, "");
	if (creature->has_ability(k_ability_ranged))
	{
		std::string shots;

		if (creature->has_ability(k_ability_unlimited_shots))
			shots = k_text_infinity_abbreviation;
		else
		{
			shots = format_string(" %i ", creature->get_shots());
			shots += k_text_shots;
		}
		text = format_string("%i", static_cast<int>(ranged_attack * 10.0f + 0.5f));
		create_text_window("ranged_attack_value", text, 0, k_justify_center, "");
		create_text_window("shots_value", shots, 0, k_justify_center, "");
	}
	else
	{
		create_text_window("ranged_attack_value", k_text_not_applicable, 16, k_justify_center, "");
		create_text_window("shots_value", k_text_not_applicable, 16, k_justify_center, "");
	}

	float melee_defense = creature->get_defense_basic(false) * creature->get_defense_bonus(false);
	float ranged_defense = creature->get_defense_basic(true) * creature->get_defense_bonus(true);

	text = format_string("%i", static_cast<int>(melee_defense * 10.0f + 0.5f));
	create_text_window("melee_defense_value", text, 0, k_justify_center, "");
	text = format_string("%i", static_cast<int>(ranged_defense * 10.0f + 0.5f));
	create_text_window("ranged_defense_value", text, 0, k_justify_center, "");

	// One point is three cells of the battlefield, as in the texts of the artifacts. The windows
	// that sell creatures show the cells: 27 for a Bandit, here 9.
	int movement = creature->get_combat_movement() / 300;

	bonus = movement - stack->get_combat_movement() / 300;
	text = format_string("%i", movement);
	if (bonus != 0)
		text += format_string(" (%+i)", bonus);
	create_text_window("movement_value", text, 0, k_justify_center, "");

	int speed = creature->get_speed();

	bonus = speed - creature->get_creature_stack()->get_speed();
	if (bonus != 0)
		text = format_string("%i (%+i)", speed, bonus);
	else
		text = format_string("%i", speed);
	create_text_window("speed_value", text, 0, k_justify_center, "");

	int spell_points = creature->get_spell_points();

	text = format_string("%i", spell_points);
	create_text_window("spell_points_value", text, 0, k_justify_center, "");

	int morale = creature->get_morale();

	if (morale == 0)
		text = "0";
	else
		text = format_string("%+i", morale);
	create_text_window("morale_text", text, 0, k_justify_center, "");

	int luck = creature->get_luck();

	if (luck == 0)
		text = "0";
	else
		text = format_string("%+i", luck);
	create_text_window("luck_text", text, 0, k_justify_center, "");
	if (hero != NULL)
	{
		std::vector<t_skill> skills = hero->get_skills();
		int                  count = skills.size();

		if (count > k_skill_count)
			count = k_skill_count;
		for (i = 0; i < count; i++)
			m_skill_icons[i]->set_skill(skills[i]);
	}
	else
	{
		t_creature const*               stack_creature = stack->get_creature();
		t_creature_traits const&        traits = stack_creature->get_traits();
		std::vector<t_creature_ability> abilities = traits.ability_list;

		for (i = 0; i < abilities.size(); i++)
			m_skill_icons[i]->set_ability(abilities[i]);
	}
}

VA(0x006a6750, 0x17)
void t_dialog_combat_creature::on_close()
{
	m_battlefield->creature_dialog_closed();
	t_popup_window::on_close();
}

bool t_dialog_combat_creature::children_handle_mouse()
{
	return true;
}

void t_dialog_combat_creature::close_click(t_button* button)
{
	close();
}

VA(0x006a6770, 0x98)
void t_dialog_combat_creature::show_cursed_spells(t_scrollbar* scrollbar, int row)
{
	int i;

	row *= k_spell_icon_count;
	for (i = 0; i < k_spell_icon_count && i + row < m_cursed_spells.size(); i++)
		m_cursed_icons[i]->set_spell(m_cursed_spells[i + row]);
	while (i < k_spell_icon_count)
	{
		m_cursed_icons[i]->set_spell(k_spell_none);
		i++;
	}
}

VA(0x006a6810, 0x98)
void t_dialog_combat_creature::show_blessed_spells(t_scrollbar* scrollbar, int row)
{
	int i;

	row *= k_spell_icon_count;
	for (i = 0; i < k_spell_icon_count && i + row < m_blessed_spells.size(); i++)
		m_blessed_icons[i]->set_spell(m_blessed_spells[i + row]);
	while (i < k_spell_icon_count)
	{
		m_blessed_icons[i]->set_spell(k_spell_none);
		i++;
	}
}

// Collects the curses and the blessings that are active on the creature and shows the first
// four of each. The Robe of the Guardian leads the blessings whenever the creature has that
// protection. Icons are made only for spells that exist, and a list of more than four gets a
// scrollbar that moves a whole row of four at a time.
VA(0x006a68b0, 0x762)
void t_dialog_combat_creature::create_spells(t_combat_creature const* creature)
{
	t_screen_rect rect;
	std::string   name;
	t_spell       spell;
	int           i;

	m_cursed_spells.clear();
	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature->is_active(spell) && is_curse(spell))
			m_cursed_spells.push_back(spell);
	}
	for (i = 0; i < m_cursed_spells.size() && i < k_spell_icon_count; i++)
	{
		name = format_string("curse_spell_%i", i + 1);
		rect = m_bitmaps->find(name)->get_rect() - m_origin;
		m_cursed_icons[i] = new t_spell_icon_window(m_cursed_spells[i], rect, m_background);
	}
	while (i < k_spell_icon_count)
	{
		m_cursed_icons[i] = NULL;
		i++;
	}
	if (m_cursed_spells.size() > k_spell_icon_count)
	{
		t_handler_2<t_scrollbar*, int> handler;
		t_scrollbar*                   scrollbar;

		rect = m_bitmaps->find("curse_scrollbar")->get_rect() - m_origin;
		scrollbar = new t_scrollbar(rect.top_left(), rect.height(), m_background, 0,
		                            (m_cursed_spells.size() - 1) / k_spell_icon_count, true);
		handler = bound_handler(*this, &t_dialog_combat_creature::show_cursed_spells);
		scrollbar->set_handler(handler);
	}

	m_blessed_spells.clear();
	if (creature->get_guardian_robe() > 0)
		m_blessed_spells.push_back(k_spell_robe_of_the_guardian);
	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature->is_active(spell) && is_blessing(spell))
			m_blessed_spells.push_back(spell);
	}
	for (i = 0; i < m_blessed_spells.size() && i < k_spell_icon_count; i++)
	{
		name = format_string("blessing_spell_%i", i + 1);
		rect = m_bitmaps->find(name)->get_rect() - m_origin;
		m_blessed_icons[i] = new t_spell_icon_window(m_blessed_spells[i], rect, m_background);
	}
	while (i < k_spell_icon_count)
	{
		m_blessed_icons[i] = NULL;
		i++;
	}
	if (m_blessed_spells.size() > k_spell_icon_count)
	{
		t_handler_2<t_scrollbar*, int> handler;
		t_scrollbar*                   scrollbar;

		rect = m_bitmaps->find("blessing_scrollbar")->get_rect() - m_origin;
		scrollbar = new t_scrollbar(rect.top_left(), rect.height(), m_background, 0,
		                            (m_blessed_spells.size() - 1) / k_spell_icon_count, true);
		handler = bound_handler(*this, &t_dialog_combat_creature::show_blessed_spells);
		scrollbar->set_handler(handler);
	}
}

// Dead in retail (never called): create_text_window() has a height and a help text besides.
//
// Evidence: equal to the debug build in size and in all 16 calls.
void t_dialog_combat_creature::create_text(char const* name, std::string const& text, t_justification justification)
{
	t_screen_rect  rect;
	t_text_window* window;

	rect = m_bitmaps->find(name)->get_rect();
	window = new t_text_window(get_font(rect.height()), rect, this, text, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	window->set_justification(justification);
}

VA(0x006a7020, 0x2e8)
void t_dialog_combat_creature::create_text_window(char const* name, std::string const& text, int height,
                                                  t_justification justification, std::string const& help)
{
	t_screen_rect  rect;
	int            font_height;
	t_text_window* window;

	rect = m_bitmaps->find(name)->get_rect();
	if (height != 0)
		font_height = height;
	else
		font_height = rect.height();
	window = new t_text_window(get_font(font_height), rect, this, text, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	window->set_justification(justification);
	window->set_center_vertical();
	window->set_right_click_text(help);
}

t_window* t_dialog_combat_creature::create_bitmap(char const* name)
{
	t_bitmap_layer* layer = m_bitmaps->find(name);

	return new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
}
