#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_stationary_adventure_object;

#include "dialog_altar.h"

#include "adv_altar.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button_cache.h"
#include "creature_select_window.h"
#include "dialog_magic_university.h"
#include "enum_operators.h"
#include "external_string.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "owned_adv_object.h"
#include "player.h"
#include "random.h"
#include "skill.h"
#include "skill_button.h"
#include "skill_icon.h"
#include "skill_properties.h"
#include "standard_fonts.h"
#include "text_window.h"

t_bitmap_group_cache k_altars_bitmaps("dialog.altars");

VA(0x0066cde0, 0x8b)
t_dialog_altar::t_dialog_altar(t_adventure_frame* frame)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
}

// Only a hero whom the altar can teach something can be chosen.
VA(0x0066cf80, 0x12f7)
t_dialog_altar::init_dialog(std::vector<t_hero*> const& heroes, t_player* player, t_skill_type skill,
                            t_stationary_adventure_object* altar)
{
	t_screen_point        origin(0, 0);
	t_screen_point        position(0, 0);
	t_screen_rect         rect;
	t_bitmap_layer const* layer;
	t_window*             window;
	t_text_window*        text_window;
	t_button*             button;
	t_skill               primary_skill;
	std::string const&    title = altar->get_text("name");
	std::string const&    text = altar->get_text("Initial");
	t_help_block const&   help = get_help_block("shared");

	m_player = player;
	m_altar = altar;
	m_bitmaps = k_altars_bitmaps.get();

	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, origin, this);

	position = m_bitmaps->find("hero_rings")->get_rect().top_left() + origin;
	m_hero_window = new t_creature_toggle_window(position, this);
	m_skill = skill;
	primary_skill.type = m_skill;
	primary_skill.mastery = k_mastery_basic;
	for (int i = 0; i < heroes.size(); i++)
	{
		m_hero_window->add(heroes[i], false, false);
		if (heroes[i]->can_learn(primary_skill) && hero_can_learn_more_skill(primary_skill.type, heroes[i]) != k_skill_none)
			m_hero_window->enable(i, true);
		else if (!heroes[i]->can_learn(primary_skill)
		         && heroes[i]->get_primary_skill_count() < k_primary_skill_limit)
			m_hero_window->enable(i, true);
		else
			m_hero_window->enable(i, false);
		m_hero_window->set_help_text(i, heroes[i]->get_name(false));
	}
	m_hero_window->set_handler(bound_handler(*this, &t_dialog_altar::hero_selection_change));
	m_hero_window->select_none();
	m_hero_window->select_first();
	m_hero_index = 0;
	hero_selection_change(0, 0);

	t_screen_point               icon_origin;
	t_cached_ptr<t_bitmap_group> frames = k_skill_frames.get();

	icon_origin = frames->find("icon")->get_rect().top_left();
	rect = m_bitmaps->find("icon")->get_rect() + icon_origin;
	window = new t_skill_icon(primary_skill, rect, this);
	rect = m_bitmaps->find("icon")->get_rect();
	layer = frames->find("released");
	icon_origin = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, rect.top_left() - icon_origin, this);

	rect = m_bitmaps->find("title")->get_rect() + origin;
	text_window = new t_text_window(get_font(20), rect, this, title, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("icon_text")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height() / 2), rect, this, get_name(primary_skill.type), t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_center_vertical();
	m_skill_text = text;
	rect = m_bitmaps->find("text")->get_rect() + origin;
	text_window = new t_text_window(get_font(20), rect, this, m_skill_text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_altar::close_click));
	button->add_hotkey(t_key_event(k_key_enter));
	set_help(button, help, "ok");
	rect = m_bitmaps->find("cancel_button")->get_rect();
	button = new t_button(g_cancel_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_altar::cancel_click));
	button->add_hotkey(t_key_event(k_key_escape));
	set_help(button, help, "cancel");

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x0066e300, 0x6e)
void t_dialog_altar::hero_selection_change(t_creature_select_window* window, t_creature_stack* creature)
{
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (m_hero_window->is_enabled(i) && m_hero_window->is_selected(i))
		{
			m_hero = m_hero_window->get_creature(i)->get_hero();
			m_hero_index = i;
		}
	}
}

DATA_AT(0x00ab7fd0)
static t_external_string const k_text_learned("learned.misc"); // Dead in retail (never used)

// A hero without the skill of the altar learns it, any other gets a random one of its secondary
// skills, or the next step of one. A new skill that the map does not allow is left out, unless
// nothing else remains.
VA(0x0066e480, 0x4b8)
void t_dialog_altar::close_click(t_button* button)
{
	t_adventure_map*     map = m_altar->get_map();
	t_skill_set const&   allowed_skills = map->get_allowed_skills();
	std::vector<t_skill> skills;
	t_skill              skill;

	skill.type = m_skill;
	skill.mastery = k_mastery_basic;
	if (m_hero->get_skill(m_skill) == k_mastery_none && m_hero->can_learn(skill))
		skills.push_back(skill);
	else
	{
		for (t_skill_type type = k_skill_tactics; type < k_skill_type_count; enum_incr(type))
		{
			t_skill_type primary = get_primary_skill(type);

			if (primary != m_skill)
				continue;

			t_skill_mastery mastery = m_hero->get_skill(type);

			if (mastery == k_mastery_grandmaster)
				continue;

			t_skill new_skill(type, enum_add(mastery, 1));

			if (!m_hero->can_learn(new_skill))
				continue;
			skills.push_back(new_skill);
		}
	}

	std::vector<t_skill> all_skills = skills;
	int                  index = 0;

	while (index < skills.size())
	{
		if (allowed_skills[skills[index].type] || skills[index].mastery > k_mastery_basic)
		{
			index++;
			continue;
		}
		else
			skills.erase(skills.begin() + index);
	}
	if (skills.empty())
		skills = all_skills;
	index = random(0, skills.size() - 1);

	std::vector<t_hero*> heroes;

	heroes.push_back(m_hero);
	display_skill(skills[index], this, heroes, m_altar->get_text("learned_skill"));
	m_hero->learn_skill(skills[index], m_player);
	m_modal_result = 1;
	close();
}

void t_dialog_altar::cancel_click(t_button* button)
{
	m_modal_result = 0;
	close();
}

// Evidence: folded with t_dialog_choose_lord::close_dialog.
void t_dialog_altar::close_dialog()
{
	if (is_open())
		cancel_click(0);
}
