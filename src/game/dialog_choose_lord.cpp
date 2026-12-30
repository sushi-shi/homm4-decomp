#include "precompiled.h"

#include "dialog_choose_lord.h"

#include <algorithm>
#include <assert.h>

#include "abstract_town.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button_cache.h"
#include "create_creature_button.h"
#include "creature_select_window.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "interface_help.h"
#include "key_event.h"
#include "portrait_size.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "skill.h"
#include "skill_properties.h"
#include "standard_fonts.h"
#include "town_window.h"

static int const k_lord_font_size = 16; // of the name, the skill and the town of a hero

DATA_AT(0x00ab8d30)
t_external_string const k_choose_lord_title("choose_lord.title");
DATA_AT(0x00ab8d18)
static t_external_string const k_choose_lord_text("choose_lord.text");
DATA_AT(0x00ab8d00)
static t_external_string const k_text_succeeded("lord_selection_suceeded.text");
DATA_AT(0x00ab8ce8)
static t_external_string const k_text_failed("lord_selection_failed.text");

namespace
{
	DATA_AT(0x00ab8ce0)
	t_bitmap_group_cache const k_bitmaps("dialog.choose_lord");

	// The better noble first, then the one who governs the town already, then the
	// one who was asked for last.
	class t_nobility_sorting_predicate
	{
	public:
		t_nobility_sorting_predicate(t_abstract_town* town)
			: m_town(town)
		{
		}

		bool operator()(t_hero* left, t_hero* right);

	private:
		t_abstract_town* m_town;
	};

	VA(0x0069ec20, 0x112)
	inline bool t_nobility_sorting_predicate::operator()(t_hero* left, t_hero* right)
	{
		int left_power = left->get_skill_power(k_skill_nobility);
		int right_power = right->get_skill_power(k_skill_nobility);

		if (left_power > right_power)
			return true;
		if (left_power < right_power)
			return false;
		if (left->get_nobility_town().get() == m_town)
		{
			if (right->get_nobility_town().get() != m_town)
				return true;
		}
		else if (right->get_nobility_town().get() == m_town)
			return false;
		return left->get_nobility_priority() > right->get_nobility_priority();
	}
}

// The list of heroes who can govern a town. The heroes are sorted before anything is built: the
// better nobility first, then the town's present governor, then the higher nobility priority.
// Only as many rows are built as there are heroes, up to the rows of the layout; the rest are
// marked empty, and the scrollbar shows only when the heroes do not fit.
VA(0x0069be40, 0x1d96)
t_dialog_choose_lord::t_dialog_choose_lord(std::vector<t_hero*> const& heroes, t_abstract_town* town, t_town_window* parent)
	: t_window(k_invisible, parent), t_adventure_frame_listener(parent->get_adventure_frame()), m_heroes(heroes),
	  m_town(town)
{
	t_nobility_sorting_predicate predicate(town);

	std::sort(m_heroes.begin(), m_heroes.end(), predicate);
	m_selected_hero = 0;

	t_bitmap_layer const* layer;
	t_window*             background;
	t_text_window*        text_window;
	t_button*             button;
	t_help_block const&   help = get_help_block("choose_lord");

	m_bitmaps = k_bitmaps.get();
	layer = m_bitmaps->find("background");
	background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	layer = m_bitmaps->find("title");
	text_window = new t_text_window(get_font(20), layer->get_rect(), background, k_choose_lord_title, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	layer = m_bitmaps->find("text");
	text_window = new t_text_window(get_font(18), layer->get_rect(), background,
	                                replace_keywords(k_choose_lord_text, "%town_name", m_town->get_name()), t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	layer = m_bitmaps->find("ok_button");
	button = new t_button(g_ok_button.get(), layer->get_rect().top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_choose_lord::ok_clicked));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));
	layer = m_bitmaps->find("cancel_button");
	button = new t_button(g_cancel_button.get(), layer->get_rect().top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_choose_lord::cancel_clicked));
	set_help(button, help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));

	layer = m_bitmaps->find("scrollbar");
	m_scrollbar = new t_scrollbar(layer->get_rect().top_left(), layer->get_rect().height(), this, 0,
	                              m_heroes.size() - k_display_count, true);
	m_scrollbar->set_handler(bound_handler(*this, &t_dialog_choose_lord::scrollbar_change));
	m_scrollbar->set_page_size(k_display_count);
	m_scrollbar->set_visible(m_heroes.size() > k_display_count);

	layer = m_bitmaps->find("hero_1");

	t_screen_point hero_origin = layer->get_rect().top_left();

	layer = m_bitmaps->find("hero_portrait");

	t_screen_rect portrait_rect = layer->get_rect() - hero_origin;

	layer = m_bitmaps->find("hero_name");

	t_screen_rect name_rect = layer->get_rect() - hero_origin;

	layer = m_bitmaps->find("nobility_skill");

	t_screen_rect skill_rect = layer->get_rect() - hero_origin;

	layer = m_bitmaps->find("town_name");

	t_screen_rect town_rect = layer->get_rect() - hero_origin;
	int           count = k_display_count;
	int           i;

	if (m_heroes.size() < count)
		count = m_heroes.size();
	for (i = 0; i < count; i++)
	{
		t_screen_point origin;

		if (i == 0)
			origin = hero_origin;
		else
		{
			layer = m_bitmaps->find(format_string("hero_%d", i + 1));
			origin = layer->get_rect().top_left();
		}
		m_displays[i].hero = i;
		layer = m_bitmaps->find("text_background");
		new t_bitmap_layer_window(layer, origin - hero_origin, this);
		m_displays[i].button = new t_toggle_button(origin + portrait_rect.top_left(), this, true);
		m_displays[i].button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_dialog_choose_lord::hero_clicked), i));
		set_help(m_displays[i].button.get(), help, "portrait");
		create_creature_button(m_displays[i].button.get(), k_creature_select_bitmaps.get().get(),
		                       m_heroes[i]->get_portrait(k_small_portrait_size, false), "", false, &m_displays[i].portraits);
		m_displays[i].name = new t_text_window(get_font(k_lord_font_size), origin + name_rect, this, "", t_pixel_24(0, 0, 0));
		m_displays[i].name->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_displays[i].name->set_justification(k_justify_center);
		set_help(m_displays[i].name.get(), help, "name");
		m_displays[i].skill = new t_text_window(get_font(k_lord_font_size), origin + skill_rect, this, "",
		                                  t_pixel_24(0, 0, 0));
		m_displays[i].skill->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_displays[i].skill->set_justification(k_justify_center);
		set_help(m_displays[i].skill.get(), help, "skill_level");
		m_displays[i].town = new t_text_window(get_font(k_lord_font_size), origin + town_rect, this, "", t_pixel_24(0, 0, 0));
		m_displays[i].town->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_displays[i].town->set_justification(k_justify_center);
		set_help(m_displays[i].town.get(), help, "current_town");
	}
	for (; i < k_display_count; i++)
		m_displays[i].hero = k_no_hero;

	t_screen_rect parent_rect = parent->get_client_rect();
	t_screen_rect rect = m_bitmaps->get_rect();

	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
	update_all_displays();
}

VA(0x0069de70, 0x1c)
void t_dialog_choose_lord::close_dialog()
{
	if (is_open())
		cancel_clicked(NULL);
}

void t_dialog_choose_lord::cancel_clicked(t_button* button)
{
	m_modal_result = k_result_cancel;
	close();
}

VA(0x0069de90, 0x44)
void t_dialog_choose_lord::hero_clicked(t_button* button, int index)
{
	int old_hero = m_selected_hero;
	int old_index;

	m_selected_hero = m_displays[index].hero;
	old_index = old_hero - m_displays[0].hero;
	if (old_index >= 0 && old_index < k_display_count)
		update_display(old_index);
	update_display(index);
}

// Retail bug: the hero gets the town before it is known who governs it. If another there has more
// Nobility, the hero is refused, but the town that the hero governed before has lost its governor.
// t_hero::visit_town() leaves such a hero in the old town.
VA(0x0069dee0, 0x37f)
void t_dialog_choose_lord::ok_clicked(t_button* button)
{
	t_hero* hero = m_heroes[m_selected_hero];

	hero->set_nobility_town(m_town);
	hero->raise_nobility_priority();

	t_hero_keyword_replacer replacer;

	replacer.add_hero(hero);
	replacer.add_keyword("%town_name", m_town->get_name());

	t_hero* lord = m_town->get_best_nobility_hero();

	if (lord == hero)
		ok_dialog(replacer(k_text_succeeded));
	else
	{
		replacer.add_keyword("%governer", lord->get_name(false));
		ok_dialog(replacer(k_text_failed));
	}
	m_modal_result = k_result_ok;
	close();
}

VA(0x0069e260, 0x2f)
void t_dialog_choose_lord::scrollbar_change(t_scrollbar* scrollbar, int position)
{
	for (int i = 0; i < k_display_count; i++)
	{
		m_displays[i].hero = position + i;
		update_display(i);
	}
}

void t_dialog_choose_lord::update_all_displays()
{
	for (int i = 0; i < k_display_count; i++)
		update_display(i);
}

VA(0x0069e290, 0x57a)
void t_dialog_choose_lord::update_display(int index)
{
	assert(index >= 0 && index < k_display_count);
	assert(m_displays[index].hero == -1 || index < m_heroes.size());
	if (m_displays[index].hero == k_no_hero)
		return;
	assert(m_displays[index].hero < m_heroes.size());
	m_displays[index].town->set_visible(true);
	m_displays[index].name->set_visible(true);
	m_displays[index].skill->set_visible(true);
	m_displays[index].button->set_visible(true);

	t_hero* hero = m_heroes[m_displays[index].hero];

	m_displays[index].name->set_text(hero->get_name(false));
	m_displays[index].skill->set_text(get_name(t_skill(k_skill_nobility, hero->get_skill(k_skill_nobility))));

	t_counted_ptr<t_abstract_town> town = hero->get_nobility_town();

	if (town.get() != NULL)
		m_displays[index].town->set_text(town->get_name());
	else
		m_displays[index].town->set_visible(false);

	std::list<t_counted_ptr<t_bitmap_layer_cache_window> >::iterator portrait;

	for (portrait = m_displays[index].portraits.begin(); portrait != m_displays[index].portraits.end(); portrait++)
		(*portrait)->set_bitmap(hero->get_portrait(k_small_portrait_size, false), false);
	m_displays[index].button->set_pressed(m_selected_hero == m_displays[index].hero);

	t_help_block const&     help = get_help_block("choose_lord");
	t_hero_keyword_replacer replacer;

	replacer.add_hero(hero);
	m_displays[index].button->set_help_balloon_text(replacer(help.get_name("portrait")));
	m_displays[index].button->set_right_click_text(replacer(help.get_help("portrait")));
	m_displays[index].button->invalidate();
}
