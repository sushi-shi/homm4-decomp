#include "precompiled.h"

#include "creature_detail_display.h"

#include "basic_dialog.h"
#include "bitmap_group.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "creature.h"
#include "creature_array_window.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "enum_operators.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "get_artifact_damage_modifier.h"
#include "hero.h"
#include "luck_icon_window.h"
#include "morale_icon_window.h"
#include "replace_keywords.h"
#include "skill_icon.h"
#include "skill_properties.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "window.h"

#include <algorithm>
#include <vector>

DATA_AT(0x00ab0bf0)
t_external_string const k_text_hero_level("hero_level.dialog");
DATA_AT(0x00ab0bd8)
t_external_string const k_text_movement("movement.dialog");

namespace
{
	// The skills of the greatest primary skill first, each primary skill before
	// its secondary skills.
	class t_sort_by_primary
	{
	public:
		t_sort_by_primary(int const* totals)
			: m_totals(totals)
		{
		}

		VA(0x0064dbc0, 0x65)
		bool operator()(t_skill const& left, t_skill const& right) const
		{
			t_skill_type left_primary = get_primary_skill(left.type);
			t_skill_type right_primary = get_primary_skill(right.type);

			if (left_primary == right_primary)
				return left.type < right.type;
			if (m_totals[left_primary] != m_totals[right_primary])
				return m_totals[left_primary] > m_totals[right_primary];
			return left_primary < right_primary;
		}

	private:
		int const* m_totals;
	};
}

VA(0x0064c470, 0x788)
void t_creature_detail_display::create(t_cached_ptr<t_bitmap_group> bitmaps, t_window* parent, t_screen_point origin,
                                       t_window* icon_parent, t_screen_point icon_origin)
{
	t_bitmap_layer const*  layer;
	t_bitmap_layer_window* window; // the parent keeps it
	int                    i;

	m_bitmaps = bitmaps;
	m_parent = parent;
	m_origin = origin;
	m_is_boat = false;
	m_name_text = create_text("creature_name", "", 0);
	m_class_text = create_text("hero_class", "", 0);
	m_health_text = create_text("creature_health", "health_text", k_text_hit_points, 0);
	m_damage_text = create_text("creature_damage", "damage_text", k_text_damage, 0);
	m_movement_text = create_text("creature_move", "move_text", k_text_movement, 12);
	m_spell_points_text = create_text("creature_mana", "mana_text", k_text_spell_points, 12);

	t_screen_point position; // Dead in retail (never used)

	layer = bitmaps->find("morale");
	if (layer == NULL)
		m_morale_icon = NULL;
	else
	{
		m_morale_icon = new t_morale_icon_window(layer->get_rect() - origin, parent);
		m_morale_icon->set_visible(false);
	}
	layer = bitmaps->find("luck");
	if (layer == NULL)
		m_luck_icon = NULL;
	else
	{
		m_luck_icon = new t_luck_icon_window(layer->get_rect() - origin, parent);
		m_luck_icon->set_visible(false);
	}
	for (i = 0; i < k_skill_icon_count; i++)
	{
		layer = bitmaps->find(format_string("creature_skill_%i", i + 1));
		if (layer == NULL)
			m_skill_icons[i] = NULL;
		else
			m_skill_icons[i] = new t_skill_icon(t_skill(), layer->get_rect() - icon_origin, icon_parent);
	}
	layer = bitmaps->find("creature icon holders");
	if (layer != NULL)
		window = new t_bitmap_layer_window(layer, -icon_origin, icon_parent);
}

// Fills the detail panel from one slot of an army; no slot or an empty one hides the texts and
// clears the skill icons. A hero shows "level and class" and the skills, a creature its count
// before the name and its abilities. The damage range includes what the artifacts add (those for
// ranged attacks if the stack shoots), and movement is shown as "left / most" in hundredths of the
// stored points.
VA(0x0064cc00, 0x87c)
void t_creature_detail_display::select_creature(t_creature_array_window* window, int slot)
{
	t_creature_array* army = window->get_army();

	if (slot < 0)
		army = NULL;
	if (army != NULL && (*army)[slot].get_number() == 0)
		army = NULL;
	if (m_name_text == NULL)
		return;

	int i;

	m_name_text->set_visible(army != NULL);
	m_class_text->set_visible(army != NULL);
	m_health_text->set_visible(army != NULL);
	m_health_text->set_center_horizontal();
	m_damage_text->set_visible(army != NULL);
	m_damage_text->set_center_horizontal();
	m_movement_text->set_visible(army != NULL);
	m_movement_text->set_center_horizontal();
	m_spell_points_text->set_visible(army != NULL);
	m_spell_points_text->set_center_horizontal();
	m_luck_icon->set_visible(army != NULL);
	m_morale_icon->set_visible(army != NULL);
	if (army == NULL)
	{
		for (i = 0; i < k_skill_icon_count; i++)
			m_skill_icons[i]->set_skill(t_skill());
		return;
	}

	t_creature_stack& stack = (*army)[slot];
	t_hero const*     hero = stack.get_hero();

	m_class_text->set_visible(hero != NULL);
	if (hero == NULL)
	{
		m_name_text->set_text(format_string("%i %s", stack.get_number(), stack.get_name(false).c_str()));
		m_name_text->set_right_click_text(get_traits(stack.get_creature_type()).help_text);
		set_skills(*stack.get_creature());
	}
	else
	{
		std::string text;

		text = replace_keywords(k_text_hero_level, "%level", format_string("%i", hero->get_level()), "%class_name",
		                        hero->get_class_name());
		m_class_text->set_text(text);
		m_class_text->set_right_click_text(hero->get_class_description());
		m_name_text->set_text(stack.get_name(false));
		set_skills(*hero);
	}

	bool is_ranged = stack.has_ability(k_ability_ranged);
	int  damage = get_artifact_damage(stack, is_ranged);
	int  damage_low = stack.get_damage_low() + damage;
	int  damage_high = stack.get_damage_high() + damage;

	m_health_text->set_text(format_string("%i", stack.get_hit_points()));
	m_damage_text->set_text(format_string("%i-%i", damage_low, damage_high));

	int maximum = army->get_max_movement(stack) / k_basic_terrain_cost;
	int movement = army->get_movement(stack) / k_basic_terrain_cost;

	m_movement_text->set_text(format_string("%i / %i", movement, maximum));
	m_spell_points_text->set_text(format_string("%i / %i", stack.get_spell_points(), stack.get_maximum_spell_points()));
	m_morale_icon->set_creature(&stack, army);
	m_morale_icon->update();
	m_luck_icon->set_creature(&stack);
	m_luck_icon->update();
}

VA(0x0064d480, 0x204)
t_text_window* t_creature_detail_display::create_text(std::string name, std::string text, int height)
{
	t_screen_rect         rect;
	t_bitmap_layer const* layer = m_bitmaps->find(name);

	if (layer == NULL)
		return NULL;
	rect = layer->get_rect() - m_origin;

	int font_height;

	if (height != 0)
		font_height = height;
	else
		font_height = rect.height();

	t_text_window* window = new t_text_window(get_font(font_height), rect, m_parent, text, t_pixel_24(0, 0, 0));

	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

VA(0x0064d690, 0x147)
t_text_window* t_creature_detail_display::create_text(std::string name, std::string label_name, std::string label, int height)
{
	t_text_window* window = create_text(name, "", height);

	if (window != NULL)
		window->set_right_justified(true);

	// Dead in retail (never read). The name is ours.
	t_text_window* label_window = create_text(label_name, label, height);

	return window;
}

void t_creature_detail_display::set_skills(t_creature const& creature)
{
	t_creature_traits const& traits = get_traits(creature.get_creature_type());
	int                      i;

	for (i = 0; i < traits.ability_list.size(); i++)
		m_skill_icons[i]->set_ability(traits.ability_list[i]);
	while (i < k_skill_icon_count)
	{
		m_skill_icons[i]->set_skill(t_skill());
		i++;
	}
}

VA(0x0064d7e0, 0x19d)
void t_creature_detail_display::set_skills(t_hero const& hero)
{
	std::vector<t_skill> skills;
	int                  totals[k_primary_skill_count];
	t_skill_type         type;
	int                  i;
	int                  count;

	memset(totals, 0, sizeof(totals));
	for (type = k_skill_tactics; type < k_skill_type_count; enum_incr(type))
	{
		t_skill_mastery mastery = hero.get_skill(type);

		if (mastery == k_mastery_none)
			continue;
		skills.push_back(t_skill(type, mastery));
		totals[get_primary_skill(type)] += mastery + 1;
	}
	std::sort(skills.begin(), skills.end(), t_sort_by_primary(totals));
	count = skills.size();
	if (count > k_skill_icon_count)
		count = k_skill_icon_count;
	for (i = 0; i < count; i++)
		m_skill_icons[i]->set_skill(skills[i]);
	for (; i < k_skill_icon_count; i++)
		m_skill_icons[i]->set_skill(t_skill());
}
