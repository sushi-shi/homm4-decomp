#include "precompiled.h"

#include "army_list_window.h"

#include "army.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "creature_stack.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "portrait_size.h"
#include "replace_keywords.h"
#include "scrollbar.h"
#include "town_properties.h"

#include <math.h>

t_bitmap_group_cache g_army_rings("adventure.army_rings");

t_army_list_window::t_army_list_window(t_screen_rect const& rect, t_window* parent, bool hide_empty_rings)
	: t_window(rect, k_invisible, parent)
{
	m_bitmaps = g_army_rings.get();
	m_armies = NULL;
	m_scrollbar = NULL;
	m_hide_empty_rings = hide_empty_rings;
	m_first_visible = 0;
	m_selected = k_no_army;

	t_screen_point        portrait_point = m_bitmaps->find("portrait")->get_rect().top_left();
	t_bitmap_layer const* background = m_bitmaps->find("empty_background");
	t_bitmap_layer const* move_image = m_bitmaps->find("move_bar");
	t_bitmap_layer const* strength_image = m_bitmaps->find("mana_bar");
	t_bitmap_layer const* frame = m_bitmaps->find("army_frame");
	t_bitmap_layer const* highlight = m_bitmaps->find("army_frame_highlight");
	i32                   height = rect.height();
	i32                   distance = frame->get_rect().height() - 4;
	t_screen_point        point(0, 0);

	while (point.y + distance <= height)
	{
		add_item(point, move_image, strength_image, portrait_point, frame, highlight, background);
		point.y += distance;
	}

	i32 i;

	for (i = 0; i < m_items.size(); i++)
		m_items[i].button->move_to_back();
}

void t_army_list_window::add_item(t_screen_point point, t_bitmap_layer const* move_image, t_bitmap_layer const* strength_image,
                                  t_screen_point portrait_point, t_bitmap_layer const* frame, t_bitmap_layer const* highlight,
                                  t_bitmap_layer const* background)
{
	t_item        item;
	i32           index = m_items.size();
	t_screen_rect rect;

	item.army = NULL;
	item.button = new t_button(point + portrait_point, this);
	item.background = new t_bitmap_layer_window(background, point, this);
	rect = move_image->get_rect() + point;
	item.move_window = new t_window(rect, k_transparent, this);
	item.move_bar = new t_window(rect - rect.top_left(), k_invisible, item.move_window);
	item.move_image = new t_bitmap_layer_window(move_image, t_screen_point(0, 0), item.move_bar, false);
	rect = strength_image->get_rect() + point;
	item.strength_window = new t_window(rect, k_transparent, this);
	item.strength_bar = new t_window(rect - rect.top_left(), k_invisible, item.strength_window);
	item.strength_image = new t_bitmap_layer_window(strength_image, t_screen_point(0, 0), item.strength_bar, false);
	item.portrait = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), t_screen_point(0, 0), item.button, true);
	item.button->set_released_image(item.portrait);
	item.button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_army_list_window::select), index));
	item.button->set_double_click_handler(add_2nd_argument(bound_handler(*this, &t_army_list_window::double_click), index));
	item.frame = new t_bitmap_layer_window(frame, point, this);
	item.highlight = new t_bitmap_layer_window(highlight, point, this);
	m_items.push_back(item);
}

t_army_list_window::~t_army_list_window()
{
	if (m_armies != NULL)
		m_armies->detach(this);
}

void t_army_list_window::attach(t_scrollbar* scrollbar)
{
	m_scrollbar = scrollbar;
	if (scrollbar == NULL)
		return;
	scrollbar->set_handler(bound_handler(*this, &t_army_list_window::on_scroll));
	set_scrollbar();
}

void t_army_list_window::set_scrollbar()
{
	i32 limits;

	if (m_first_visible == 0)
		limits = k_shows_first_army;
	else
		limits = 0;
	if (m_first_visible == get_max_index())
		limits |= k_shows_last_army;
	m_limit_handler(limits);
	if (m_scrollbar)
	{
		m_scrollbar->set_limits(0, get_max_index());
		m_scrollbar->set_position(m_first_visible);
		m_scrollbar->set_visible(is_visible() && get_max_index() > 0);
	}
}

void t_army_list_window::detach()
{
	m_armies = NULL;
}

void t_army_list_window::inserted(i32 index)
{
	if (index < m_first_visible)
		m_first_visible++;
	if (index < m_selected)
		m_selected++;
	set_scrollbar();
}

// On the adventure map the page keys never get here: the list of towns stands in front and always
// takes them.
bool t_army_list_window::key_down(t_key_event event)
{
	i32 selected = m_selected; // Never read

	if (event.check_key_event(k_key_page_up))
	{
		move_selection(-1, false);
		return true;
	}
	if (event.check_key_event(k_key_page_down))
	{
		move_selection(1, false);
		return true;
	}
	return t_window::key_down(event);
}

void t_army_list_window::removed(i32 index)
{
	if (index <= m_first_visible && m_first_visible > 0)
		m_first_visible--;
	if (index == m_selected)
		m_selected = k_no_army;
	if (index <= m_selected && m_selected >= 0)
		m_selected--;
	set_scrollbar();
}

void t_army_list_window::set_army_array(t_army_array* armies)
{
	if (armies == m_armies)
		return;
	if (m_armies != NULL)
		m_armies->detach(this);
	armies->attach(this);
	m_armies = armies;
	m_first_visible = 0;
	m_selected = k_no_army;
	update();
}

static t_external_string const k_text_right_click_hero("army_list_right_click_hero.misc");
static t_external_string const k_text_right_click_creature("army_list_right_click_creature.misc");

// Shows the part of the image of a bar that the value makes of the maximum.
static void set_bar_height(i32 value, i32 maximum, t_window* bar, t_window* image, t_window* window, std::string const& text)
{
	i32           height = image->get_height();
	i32           bar_height = value * height / maximum;
	t_screen_rect rect = bar->get_screen_rect();

	if (bar_height > height)
		bar_height = height;
	rect.top = rect.bottom - bar_height;
	bar->move_screen_rect(rect, false);
	image->set_help_balloon_text(text);
	window->set_help_balloon_text(text);
}

void t_army_list_window::update()
{
	std::string         text;
	i32                 army_index = m_first_visible;
	i32                 i = 0;
	t_help_block const& help = get_help_block("shared");

	while (army_index < m_armies->size() && i < m_items.size())
	{
		t_army*           army = (*m_armies)[army_index];
		t_creature_stack& leader = army->get_creatures().get_leader();
		t_item&           item = m_items[i];

		item.army = army;
		item.portrait->set_bitmap(leader.get_portrait(k_small_portrait_size, false), false);
		item.portrait->set_help_balloon_text(leader.get_name(false));

		t_hero const* hero = leader.get_hero();

		if (hero != NULL)
		{
			std::string hero_text;

			hero_text = replace_keywords(k_text_right_click_hero, "%name", hero->get_name(false), "%level",
                                format_string("%i", hero->get_level()), "%class", hero->get_class_name());
			text = replace_keywords(hero_text, "%align", get_alignment_name(hero->get_alignment()));
		}
		else
			text = replace_keywords(k_text_right_click_creature, "%number", format_string("%i", leader.get_number()), "%name",
                           leader.get_name(false));
		item.portrait->set_right_click_text(text);
		if (item.portrait->get_bitmap() != NULL)
			item.background->set_visible(false);
		else
			item.background->set_visible(true);

		i32 value = army->get_movement();

		if (value < army->get_next_step_cost())
			value = 0;
		text = replace_keywords(help.get_name("army_ring_distance"), "%distance", format_string("%i", value / k_basic_terrain_cost));
		set_bar_height(value, k_full_bar_movement, item.move_bar, item.move_image, item.move_window, text);
		item.move_image->set_right_click_text(help.get_help("army_ring_distance"));

		// The strength grows with the logarithm of the experience: the bar is empty
		// at 100 and full at 18,000.
		//
		//     experience   100   366   1342   4914   18000
		//     bar          0     1/4   1/2    3/4    full
		value = army->get_creatures().get_experience_value();
		value = (log(value) - log(100.0)) * 1000.0;

		i32 maximum = (log(18000.0) - log(100.0)) * 1000.0;

		set_bar_height(value, maximum, item.strength_bar, item.strength_image, item.strength_window, help.get_name("army_ring_strength"));
		item.strength_image->set_right_click_text(help.get_help("army_ring_strength"));
		item.button->set_visible(true);
		item.move_window->set_visible(true);
		item.strength_window->set_visible(true);
		i++;
		army_index++;
	}
	while (i < m_items.size())
	{
		t_item& item = m_items[i];

		item.army = NULL;
		item.button->set_visible(false);
		item.move_window->set_visible(false);
		item.strength_window->set_visible(false);
		if (m_hide_empty_rings && i > 0)
		{
			item.frame->set_visible(false);
			item.highlight->set_visible(false);
			item.background->set_visible(false);
		}
		else
			item.background->set_visible(true);
		i++;
	}
	set_scrollbar();
	set_highlight(m_selected);
}

void t_army_list_window::set_highlight(i32 index)
{
	i32 i;

	m_selected = index;
	index = m_selected - m_first_visible;
	for (i = 0; i < m_items.size(); i++)
	{
		t_item& item = m_items[i];

		bool    is_visible = i != index && (!m_hide_empty_rings || i == 0 || i < m_armies->size());

		item.frame->set_visible(is_visible);
		item.highlight->set_visible(i == index);
	}
}

void t_army_list_window::select(t_button* button, i32 index)
{
	if (m_armies == NULL)
		return;
	if (index + m_first_visible >= m_armies->size())
		return;
	set_highlight(index + m_first_visible);
	m_select_handler((*m_armies)[m_selected]);
}

void t_army_list_window::double_click(t_button* button, i32 index)
{
	if (m_armies == NULL)
		return;
	if (index + m_first_visible >= m_armies->size())
		return;
	m_double_click_handler((*m_armies)[index + m_first_visible]);
}

void t_army_list_window::on_scroll(t_scrollbar* scrollbar, i32 position)
{
	if (m_first_visible == position)
		return;
	m_first_visible = position;
	update();
}

// Retail bug: for NULL or an army outside the list, i is -1 and the list jumps to the top.
// t_town_list_window::select_town() checks first.
void t_army_list_window::select_army(t_army* army)
{
	if (m_selected >= 0 && (*m_armies)[m_selected].get() == army)
		return;

	i32 i = m_armies->size();

	while (i-- != 0)
	{
		if ((*m_armies)[i].get() == army)
			break;
	}
#if HOMM4_FIX_BUGS
	// An army that is not in the list leaves the list where it is.
	if (i < 0)
		;
	else if (i < m_first_visible)
#else
	if (i < m_first_visible)
#endif
		set_first_visible(i);
	else if (i >= m_first_visible + m_items.size())
		set_first_visible(i - m_items.size() + 1);
	set_highlight(i);
}

void t_army_list_window::set_first_visible(i32 index)
{
	if (index < 0)
		index = 0;
	if (index > get_max_index())
		index = get_max_index();
	m_first_visible = index;
	update();
}

// Works only forwards: size() is unsigned, so a distance below 0 ends the loop after one step,
// whether that army sleeps or not. The only caller moves by 1.
void t_army_list_window::move_selection_over_sleepers(i32 distance, bool wrap)
{
	i32     moved = 0;
	t_army* army = NULL;

	do
	{
		army = move_selection(distance, wrap);
		moved += distance;
	} while (moved < m_armies->size() && army->get_sleeping());
	select(NULL, m_selected - m_first_visible);
}

t_army* t_army_list_window::move_selection(i32 distance, bool wrap)
{
	if (!m_armies || m_armies->empty())
		return NULL;

	i32 index = m_selected + distance;

	if (index < 0)
	{
		if (wrap)
			index = m_armies->size() - 1;
		else
			index = 0;
	}
	if (index >= m_armies->size())
	{
		if (wrap)
			index = 0;
		else
			index = m_armies->size() - 1;
	}

	t_army* army = (*m_armies)[index];

	select_army(army);
	return (*m_armies)[m_selected];
}

void t_army_list_window::on_visibility_change()
{
	if (m_scrollbar != NULL)
		m_scrollbar->set_visible(is_visible() && get_max_index() > 0);
}
