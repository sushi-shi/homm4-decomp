#include "precompiled.h"

#include "army_info_window.h"

#include "abbreviate_number.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "army.h"
#include "army_dialog_garrison.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_info_window.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "estimate_outcome.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "get_artifact_damage_modifier.h"
#include "handler.h"
#include "hero.h"
#include "interface_help.h"
#include "luck_icon_window.h"
#include "morale_icon_window.h"
#include "ownable_garrisonable_adv_object.h"
#include "player.h"
#include "player_color.h"
#include "replace_keywords.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "town.h"
#include "town_prison_window.h"
#include "town_properties.h"

#include <string>
#include <vector>

DATA_AT(0x00a99e70)
extern t_external_string const k_text_shots("shots.dialog");
DATA_AT(0x00a99e68)
t_bitmap_group_cache           k_army_info_bitmaps("dialog.army_right_click");

VA(0x0053a1c0, 0x41d)
t_army_info_window::t_army_info_window(t_creature_array* army, t_skill_mastery information_level, t_window* parent)
	: t_window(k_invisible, parent), t_adventure_frame_listener(static_cast<t_adventure_frame*>(parent))
{
	t_screen_rect rect;

	m_bitmaps = k_army_info_bitmaps.get();
	m_army = army;
	m_army_layout = g_army_layout.get();
	m_information_level = information_level;
	m_is_boat = army->is_boat();
	m_army_object = dynamic_cast<t_counted_object*>(m_army);

	t_screen_point  origin(0, 0);
	t_screen_point  point(0, 0);
	t_bitmap_layer* layer = m_bitmaps->find("background");

	m_background = new t_bitmap_layer_window(layer, origin, this);
	create_icons();
	create_text_windows();
	create_buttons();
	rect = m_bitmaps->find("creature_circles")->get_rect();
	point = rect.top_left();
	m_creatures = new t_creature_info_window(point, army, m_information_level, t_creature_info_window::k_layout_single,
	                                         m_background);
	m_creatures->set_select_handler(bound_handler(*this, &t_army_info_window::army_select));
	m_selected = t_creature_array::k_no_slot;
	m_creatures->select_first();

	t_screen_rect parent_rect;

	parent_rect = get_parent()->get_client_rect();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

// The icons of the statistics, each at its layer on the background. The four for attack and
// defense take their help from the block of the army screen, the others from the shared block;
// morale and luck have windows of their own. Five places of 52 by 52 for skills follow, at
// "skill_1" to "skill_5", and the frame for the skills comes over them last.
VA(0x0053a7d0, 0x11da)
void t_army_info_window::create_icons()
{
	t_screen_rect          rect;
	t_screen_point         origin(0, 0);
	t_help_block const&    help = get_help_block("shared");
	t_help_block const&    army_help = get_help_block("army_screen");
	t_bitmap_layer*        layer;
	t_bitmap_layer_window* window;
	int                    i;

	layer = m_bitmaps->find("damage");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, help, "damage");
	layer = m_bitmaps->find("melee_attack");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, army_help, "melee_attack");
	layer = m_bitmaps->find("melee_defense");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, army_help, "melee_defense");
	layer = m_bitmaps->find("hit_points");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, help, "hit_points");
	rect = m_bitmaps->find("morale")->get_rect();
	m_morale_icon = new t_morale_icon_window(rect, m_background);
	layer = m_bitmaps->find("speed");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, help, "speed");
	layer = m_bitmaps->find("movement");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, help, "adventure_movement");
	layer = m_bitmaps->find("ranged_attack");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, army_help, "ranged_attack");
	layer = m_bitmaps->find("ranged_defense");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, army_help, "ranged_defense");
	layer = m_bitmaps->find("shots");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, help, "shots");
	layer = m_bitmaps->find("spell_points");
	window = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(window, help, "spell_points");
	rect = m_bitmaps->find("luck")->get_rect();
	m_luck_icon = new t_luck_icon_window(rect, m_background);
	layer = m_bitmaps->find("experience");
	m_experience_icon = new t_bitmap_layer_window(layer, origin, m_background);
	set_help(m_experience_icon, help, "experience");

	t_screen_point position(0, 0);

	for (i = 0; i < k_skill_count; i++)
	{
		rect = t_screen_rect(0, 0, k_skill_icon_size, k_skill_icon_size);
		position = m_bitmaps->find(format_string("skill_%i", i + 1))->get_rect().top_left();
		position += origin;
		rect += position;
		m_skills[i] = new t_skill_icon(rect, m_background);
	}
	layer = m_bitmaps->find("skills_frame");
	window = new t_bitmap_layer_window(layer, origin, m_background);
}

VA(0x0053b9b0, 0x793)
void t_army_info_window::create_buttons()
{
	t_help_block const&    help = get_help_block("shared");
	t_help_block const&    army_help = get_help_block("army_info");
	t_button*              button;
	t_screen_rect          rect;
	t_handler_1<t_button*> handler;

	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), m_background, "");
	handler = bound_handler(*this, &t_army_info_window::close_click);
	button->set_click_handler(handler);
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));
	if (m_information_level < k_mastery_grandmaster)
		return;
	if (m_army->get_town() != NULL)
	{
		button = create_button(m_bitmaps, "town", m_background, t_screen_point(0, 0));
		handler = bound_handler(*this, &t_army_info_window::open_town_click);
		button->set_click_handler(handler);
		set_help(button, army_help, "open_town");
	}
	else if (m_army->get_ownable_garrison() != NULL)
	{
		button = create_button(m_bitmaps, "town", m_background, t_screen_point(0, 0));
		handler = bound_handler(*this, &t_army_info_window::open_garrison_click);
		button->set_click_handler(handler);
		set_help(button, army_help, "open_garrison");
	}
	else if (m_army->get_army() != NULL)
	{
		button = create_button(m_bitmaps, "army", m_background, t_screen_point(0, 0));
		handler = bound_handler(*this, &t_army_info_window::open_army_click);
		button->set_click_handler(handler);
		set_help(button, army_help, "open_army");
	}
}

DATA_AT(0x00a99e50)
static t_external_string const k_text_right_click_neutral_army("right_click_title.neutral_army");
DATA_AT(0x00a99e38)
static t_external_string const k_text_right_click_your_army("right_click_title.your_army");
DATA_AT(0x00a99e20)
static t_external_string const k_text_right_click_other_army("right_click_title.other_army");

// The title and the text windows for the statistics, each in the rectangle of its layer and,
// except for the damage with 14, in a font as high as that rectangle. The title says whether
// the army is the local player's, neutral or of another colour; creatures that are no army get
// the name of their object. The expected outcome of a fight stands in the layer "stealth" and
// is filled in only from the expert level of information on.
VA(0x0053c480, 0x2226)
void t_army_info_window::create_text_windows()
{
	t_screen_rect  rect;
	t_pixel_24     color(0, 0, 0);
	t_pixel_24     shadow_color(200, 200, 200);
	std::string    title;
	t_army*        army = m_army->get_army();
	t_text_window* window;

	if (army != NULL)
	{
		int              owner = army->get_owner_number();
		t_adventure_map* map = army->get_map();

		assert(map != NULL);
		if (owner < 0 || !map)
			title = k_text_right_click_neutral_army;
		else if (owner == map->get_local_player_number())
			title = k_text_right_click_your_army;
		else
			title = replace_keywords(k_text_right_click_other_army, "%color",
			                         get_player_color_name(map->get_player(owner).get_color()));
	}
	else
	{
		t_adventure_object* object = m_army->get_adventure_object();

		assert(object != NULL);
		if (object != NULL)
			title = object->get_name();
	}
	rect = m_bitmaps->find("title")->get_rect();
	window = new t_text_window(get_font(rect.height()), rect, m_background, title, color);
	window->set_drop_shadow(true, shadow_color);
	window->set_justification(k_justify_center);
	rect = m_bitmaps->find("level")->get_rect();
	m_level_text = new t_text_window(get_font(rect.height()), rect, m_background, "", color);
	m_level_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("alignment")->get_rect();
	m_alignment_text = new t_text_window(get_font(rect.height()), rect, m_background, "", color);
	m_alignment_text->set_drop_shadow(true, shadow_color);

	std::string outcome;

	if (m_information_level >= k_mastery_expert)
		outcome = get_outcome_text(*m_army);
	rect = m_bitmaps->find("stealth")->get_rect();
	m_outcome_text = new t_text_window(get_font(rect.height()), rect, m_background, outcome, color);
	m_outcome_text->set_drop_shadow(true, shadow_color);
	rect = m_bitmaps->find("damage_text")->get_rect();
	m_damage_text = new t_text_window(get_font(14), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_damage_text->set_center_horizontal();
	rect = m_bitmaps->find("melee_attack_text")->get_rect();
	m_melee_attack_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_melee_attack_text->set_center_horizontal();
	rect = m_bitmaps->find("melee_defense_text")->get_rect();
	m_melee_defense_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_melee_defense_text->set_center_horizontal();
	rect = m_bitmaps->find("hit_points_text")->get_rect();
	m_hit_points_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_hit_points_text->set_center_horizontal();
	rect = m_bitmaps->find("morale_text")->get_rect();
	m_morale_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_morale_text->set_center_horizontal();
	rect = m_bitmaps->find("luck_text")->get_rect();
	m_luck_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_luck_text->set_center_horizontal();
	rect = m_bitmaps->find("speed_text")->get_rect();
	m_speed_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_speed_text->set_center_horizontal();
	rect = m_bitmaps->find("movement_text")->get_rect();
	m_movement_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_movement_text->set_center_horizontal();
	rect = m_bitmaps->find("ranged_attack_text")->get_rect();
	m_ranged_attack_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_ranged_attack_text->set_center_horizontal();
	rect = m_bitmaps->find("ranged_defense_text")->get_rect();
	m_ranged_defense_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_ranged_defense_text->set_center_horizontal();
	rect = m_bitmaps->find("shots_text")->get_rect();
	m_shots_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_shots_text->set_center_horizontal();
	rect = m_bitmaps->find("spell_points_text")->get_rect();
	m_spell_points_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_spell_points_text->set_center_horizontal();
	rect = m_bitmaps->find("experience_text")->get_rect();
	m_experience_text = new t_text_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_experience_text->set_center_horizontal();
}

void t_army_info_window::close_click(t_button* button)
{
	close();
}

VA(0x0053e6b0, 0x3a9)
void t_army_info_window::army_select(t_creature_info_window* window, int slot)
{
	if (m_selected == slot)
		return;
	m_selected = slot;
	if (slot == t_creature_array::k_no_slot)
		return;

	t_creature_stack const* stack = m_creatures->get_selected_army();
	t_creature_array const* army = m_creatures->get_army(); // Dead in retail (never used)
	std::string             text;
	t_hero const*           hero = stack->get_hero();

	if (hero != NULL)
	{
		text = hero->get_class_name();
		text = replace_keywords(k_text_class_level, "%level", format_string("%i", hero->get_level())) + " " + text;
	}
	else
	{
		if (m_information_level < k_mastery_advanced)
			text = stack->get_name(false, 2);
		else
			text = stack->get_name(false);
		text = capitalize_words(text);
	}
	m_level_text->set_text(text);
	m_alignment_text->set_text(capitalize_words(get_alignment_name(stack->get_alignment())));
	show_stats();
	show_skills();
}

VA(0x0053ea60, 0x1ab)
void t_army_info_window::show_skills()
{
	int i;

	for (i = 0; i < k_skill_count; i++)
	{
		t_skill none = t_skill(k_skill_none, k_mastery_none);

		m_skills[i]->set_skill(none);
		m_skills[i]->set_ability(k_ability_none);
	}

	t_creature_stack const* stack = m_creatures->get_selected_army();

	if (stack == NULL)
		return;

	t_hero const* hero = stack->get_const_hero();

	if (hero != NULL)
	{
		if (m_information_level < k_mastery_master)
			return;

		std::vector<t_skill> skills = hero->get_skills();
		int                  count = skills.size();

		if (count > k_skill_count)
			count = k_skill_count;
		for (i = 0; i < count; i++)
			m_skills[i]->set_skill(skills[i]);
	}
	else
	{
		t_creature const* creature = stack->get_const_creature();

		if (creature != NULL)
		{
			t_creature_traits const&        traits = creature->get_traits();
			std::vector<t_creature_ability> abilities = traits.ability_list;

			// No creature has more than four.
			for (i = 0; i < abilities.size(); i++)
				m_skills[i]->set_ability(abilities[i]);
		}
	}
}

VA(0x0053ec10, 0xb8)
void t_army_info_window::open_army_click(t_button* button)
{
	t_counted_ptr<t_army_info_window> self(this);
	t_army*                           army = m_army->get_army();

	assert(army != NULL);
	close();
	if (army != NULL && army->is_on_map() && army->get_information_level() >= k_mastery_grandmaster)
		m_frame->run_army_dialog(army, NULL, t_creature_array::k_no_slot, true, t_handler());
}

VA(0x0053ecd0, 0x9d)
void t_army_info_window::open_town_click(t_button* button)
{
	t_counted_ptr<t_army_info_window> self(this);
	t_town*                           town = m_army->get_town();

	assert(town != NULL);
	close();
	if (town != NULL && town->get_information_level() >= k_mastery_grandmaster)
		m_frame->do_town_dialog(town, NULL);
}

VA(0x0053ed70, 0x136)
void t_army_info_window::open_garrison_click(t_button* button)
{
	t_counted_ptr<t_army_info_window>  self(this);
	t_adventure_map*                   map = m_frame->get_map();
	t_ownable_garrisonable_adv_object* garrison = m_army->get_ownable_garrison();

	assert(garrison != NULL);
	close();
	if (garrison != NULL && garrison->get_information_level() >= k_mastery_grandmaster)
	{
		if (garrison->get_owner_number() == map->get_local_player_number())
			garrison->run_garrison_dialog(NULL);
		else
		{
			t_counted_ptr<t_army_dialog_garrison> dialog = new t_army_dialog_garrison(
				garrison, NULL, m_frame, NULL, t_creature_array::k_no_slot);

			dialog->run_modal();
		}
	}
}

VA(0x0053eeb0, 0xe2e)
void t_army_info_window::show_stats()
{
	t_creature_stack const* stack = m_creatures->get_selected_army();
	t_creature_array const* army = m_creatures->get_army();
	std::string             text;

	if (stack == NULL)
		return;
	if (m_information_level < k_mastery_master)
		return;
	if (stack->get_wounds() > 0)
		text = format_string("%i\n(%i)", stack->get_hit_points() - stack->get_wounds(), stack->get_hit_points());
	else
		text = format_string("%i", stack->get_hit_points());
	m_hit_points_text->set_text(text);

	float melee_offense = stack->get_offense(false, *army);
	float ranged_offense = stack->get_offense(true, *army);
	bool  is_ranged = stack->has_ability(k_ability_ranged);
	int   artifact_damage = get_artifact_damage(*stack, is_ranged);
	int   low_damage = stack->get_damage_low() + artifact_damage;
	int   high_damage = stack->get_damage_high() + artifact_damage;
	// Evidence: the debug build has 4 bytes in the frame for it and 7 of code.
	int   bonus = 0; // Dead in retail (never read): the dialog of a creature in combat adds one here

	if (low_damage < 1)
		low_damage = 1;
	if (high_damage < 1)
		high_damage = 1;
	m_damage_text->set_text(format_string("%i-%i", low_damage, high_damage));
	text = format_string("%i", static_cast<int>(melee_offense * 10.0f + 0.5f));
	m_melee_attack_text->set_text(text);

	float melee_defense = stack->get_defense(false, *army);
	float ranged_defense = stack->get_defense(true, *army);

	text = format_string("%i", static_cast<int>(melee_defense * 10.0f + 0.5f));
	m_melee_defense_text->set_text(text);
	text = format_string("%i", static_cast<int>(ranged_defense * 10.0f + 0.5f));
	m_ranged_defense_text->set_text(text);
	if (stack->has_ability(k_ability_ranged))
	{
		std::string shots;

		if (stack->has_ability(k_ability_unlimited_shots))
			shots = k_text_infinity_abbreviation;
		else
		{
			shots = format_string(" %i ", stack->get_shots());
			shots += k_text_shots;
		}
		text = format_string("%i", static_cast<int>(ranged_offense * 10.0f + 0.5f));
		m_ranged_attack_text->set_text(text);
		m_shots_text->set_text(shots);
	}
	else
	{
		m_ranged_attack_text->set_text(k_text_not_applicable);
		m_shots_text->set_text(k_text_not_applicable);
	}

	int maximum_movement = army->get_max_movement(*stack) / k_basic_terrain_cost;
	int movement = army->get_movement(*stack) / k_basic_terrain_cost;

	m_movement_text->set_text(format_string("%i\n(%i)", movement, maximum_movement));
	m_speed_text->set_text(format_string("%i", stack->get_speed(*army)));

	t_hero const* hero = stack->get_hero();

	if (hero == NULL)
	{
		m_experience_text->set_text("");
		m_experience_icon->set_right_click_text(get_element_help("shared", "creature_experience"));
	}
	else
	{
		text = abbreviate_number(hero->get_experience(), *m_experience_text->get_font(), m_experience_text->get_width());
		m_experience_text->set_text(text);

		std::string help_text;
		int         needed = hero->get_experience_needed_for_next_level();

		if (needed != 0)
			help_text = replace_keywords(get_element_help("shared", "show_experience"), "%amount",
			                             format_string("%d", needed));
		else
			help_text = get_element_help("shared", "show_experience_full");
		m_experience_icon->set_right_click_text(help_text);
	}
	m_spell_points_text->set_text(format_string("%i", stack->get_spell_points()));

	int luck = stack->get_luck(*army);

	m_luck_text->set_text(format_string("%i", luck));
	m_luck_icon->set_value(luck);

	int morale = stack->get_morale(*army);

	m_morale_text->set_text(format_string("%i", morale));
	m_morale_icon->set_value(morale);
}

// Evidence: folded with the ordinary functions at 0x00840b10, so this one is no inline function.
// The Mac version has it at this place (0x157e10).
void t_army_info_window::close_dialog()
{
	if (is_open())
		close();
}

VA(0x0053fce0, 0xb0)
void run_army_info_window(t_creature_array* army, t_adventure_frame* frame)
{
	t_adventure_object*               object = army->get_adventure_object();
	t_skill_mastery                   information_level = object->get_information_level();
	t_counted_ptr<t_army_info_window> window = new t_army_info_window(army, information_level, frame);

	window->run_modal();
}
