#include "precompiled.h"

#include "kingdom_overview_window.h"

#include "abbreviate_number.h"
#include "abstract_adventure_map.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "army.h"
#include "army_array.h"
#include "army_list_window.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "buffer_window.h"
#include "building_traits.h"
#include "button.h"
#include "button_cache.h"
#include "cached_grail_data_source.h"
#include "caravan.h"
#include "caravan_set.h"
#include "center_map_window.h"
#include "convert_16_bit.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "creature_rings.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "dib_section.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "get_artifact_damage_modifier.h"
#include "handler.h"
#include "hero.h"
#include "interface_help.h"
#include "luck_icon_window.h"
#include "material_array.h"
#include "material_keywords.h"
#include "micro_map_window.h"
#include "mini_map_renderer.h"
#include "morale_icon_window.h"
#include "options.h"
#include "ownable_garrisonable_adv_object.h"
#include "paint_surface.h"
#include "player.h"
#include "replace_keywords.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "skill.h"
#include "skill_properties.h"
#include "spellbook_window.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"
#include "town.h"
#include "town_list.h"
#include "town_list_bitmaps.h"
#include "adv_object_list_image.h"
#include "portrait_size.h"
#include "town_window.h"

#include <math.h>
#include <string>
#include <vector>

t_external_string const k_text_day("day.text");
namespace
{
	t_bitmap_group_cache k_kingdom_overview_layout_bitmaps("dialog.kingdom_overview.layout");
	t_bitmap_group_cache k_kingdom_overview_army_list_bitmaps("dialog.kingdom_overview.army_list");
	t_bitmap_group_cache k_kingdom_overview_hero_list_bitmaps("dialog.kingdom_overview.hero_list");
	t_bitmap_group_cache k_kingdom_overview_town_list_bitmaps("dialog.kingdom_overview.town_list");

	t_external_string const k_text_title("kingdom_overview_title.misc");
	t_external_string const k_text_army_list("kingdom_overview_army_list.misc");
	t_external_string const k_text_hero_list("kingdom_overview_hero_list.misc");
	t_external_string const k_text_town_list("kingdom_overview_town_list.misc");
	t_external_string const k_text_garrison("kingdom_overview_garrison.misc");
	t_external_string const k_text_hire("kingdom_overview_hire.misc");
	t_external_string const k_text_gold("kingdom_overview_gold.misc");

	static char const* g_ring_names[k_ring_rows][k_ring_columns] = {
		{"top_left", "top", "top_right"},
		{"left", "middle", "right"},
		{"bottom_left", "bottom", "bottom_right"},
	};

	t_ring_place const k_ring_positions[] = {{1, 0}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 2}};

	i32 const k_ring_count = ELEMENTS_OF(k_ring_positions);

	// The creatures that a town can hire, in a row of rings.
	class t_town_creature_window : public t_window
	{
	public:
		t_town_creature_window(t_screen_point const& point, std::vector<t_creature_type> creatures, t_window* parent);
	};
}

t_town_creature_window::t_town_creature_window(t_screen_point const& point, std::vector<t_creature_type> creatures,
                                               t_window* parent)
	: t_window(t_screen_rect(point.x, point.y, point.x, point.y), k_invisible, parent)
{
	t_cached_ptr<t_bitmap_group> rings = g_creature_rings.get();
	t_bitmap_layer const*        layers[k_ring_rows][k_ring_columns];
	t_bitmap_layer const*        highlights[k_ring_rows][k_ring_columns];
	t_bitmap_layer const*        ring;
	t_bitmap_layer_window*       window;
	t_screen_point               offset;
	t_screen_point               portrait_point;
	std::string                  ring_name;
	i32                          row;
	i32                          column;
	i32                          i;

	for (row = 0; row < k_ring_rows; row++)
	{
		for (column = 0; column < k_ring_columns; column++)
		{
			ring_name = g_ring_names[row][column];
			layers[row][column] = rings->find(ring_name);
			ring_name += "_highlight";
			highlights[row][column] = rings->find(ring_name);
		}
	}

	t_screen_rect  portrait_rect = rings->find("portrait")->get_rect();
	t_screen_point portrait_offset = portrait_rect.top_left(); // Never read
	t_screen_point origin;

	origin.x = 0;
	origin.y = 0;
	ring = layers[1][0];
	origin.x += ring->get_width() / 2;

	for (i = 0; i < k_ring_count; i++)
	{
		row = k_ring_positions[i].row;
		column = k_ring_positions[i].column;
		ring = layers[row][column];
		offset = -ring->get_rect().top_left();
		portrait_point = origin + portrait_rect.top_left() + offset;
		window = new t_bitmap_layer_window(t_cached_ptr<t_bitmap_layer>(), portrait_point, this);
		if (i < creatures.size())
		{
			window->set_bitmap(get_creature_portrait(creatures[i], k_small_portrait_size), false);
			window->set_help_balloon_text(get_creature_name(creatures[i], -1, false, false));
		}
		window = new t_bitmap_layer_window(ring, origin + offset, this);
		origin.x += ring->get_width();
	}
	set_size_from_children();
}

t_center_map_window::t_center_map_window(t_abstract_adventure_map const& adventure_map, t_screen_rect const& rect,
                                         t_adventure_map_window* adventure_map_window, t_window* parent)
	: t_window(k_opaque, parent), t_mini_map_renderer(adventure_map, adventure_map_window->get_frame()->get_team_view()),
	  m_adventure_map_window(adventure_map_window)
{
	init(rect);
	resize(rect.size());
	m_dragging = false;
}

void t_center_map_window::paint(t_paint_surface& surface)
{
	update(surface.get_rect());
	surface.draw_direct(t_screen_point(0, 0), *m_back_buffer, m_back_buffer->get_rect());
}

t_shared_ptr<t_abstract_bitmap<u16> > t_center_map_window::create_back_buffer(t_screen_point const& size)
{
	m_back_buffer = new t_dib_section<u16>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	return m_back_buffer;
}

void t_center_map_window::on_rect_dirtied(t_screen_rect const& rect)
{
	invalidate(rect);
}

void t_center_map_window::on_size_change(t_screen_rect const& rect)
{
	resize(rect.size());
}

void t_center_map_window::on_view_level_changed(i32 level)
{
}

void t_center_map_window::on_view_resized(t_screen_point const& size)
{
}

// Never called.
void t_center_map_window::center_view(t_screen_point point)
{
	if (!m_dragging)
		return;

	t_screen_point map_view_size = get_adventure_map().get_view_size();
	t_screen_point mini_view_size = get_view_size();

	point.x = point.x * map_view_size.x / mini_view_size.x;
	point.y = point.y * map_view_size.y / mini_view_size.y;
	m_adventure_map_window->center_view(point);
}

// Builds the kingdom overview of a player, centred in the parent. Each resource shows what the
// kingdom owns and, as "amount/day", what it earns on the present day, both shortened to fit; a
// right click on its icon gives the text of that income. The lists of armies, heroes and towns
// are all built here, and the window opens on the towns.
t_kingdom_overview_window::t_kingdom_overview_window(t_window* parent, t_adventure_frame* frame, t_player* player)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame)
{
	t_screen_rect rect;

	m_player = player;
	m_adventure_map_window = frame->get_map_window();

	t_screen_rect parent_rect;

	m_layout = k_kingdom_overview_layout_bitmaps.get();
	parent_rect = get_parent()->get_client_rect();
	rect = m_layout->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_screen_point         origin(0, 0);
	t_bitmap_layer const*  layer;
	t_window*              window;
	t_text_window*         text_window;

	layer = m_layout->find("background");
	window = new t_bitmap_layer_window(layer, origin, this);

	rect = m_layout->find("title")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_title);
	text_window->set_center_horizontal();

	t_adventure_map*        map = frame->get_map();
	i32                     day = map->get_day();
	std::string             name;
	t_material_array const& funds = player->get_funds();
	t_material_array const& income = player->get_income(day);
	t_help_block const&     material_help = get_help_block("material_display");

	i32 i;

	for (i = 0; i < k_material_count; i++)
	{
		std::string income_text;

		layer = m_layout->find(k_material_keyword[i]);
		window = new t_bitmap_layer_window(layer, origin, this);
		window->set_help_balloon_text(k_material_keyword[i]);
		set_help(window, material_help, k_material_keyword[i]);
		player->get_income_text(day, i, income_text);
		window->set_right_click_text(income_text);
		name = format_string("%s_owned", k_material_keyword[i]);
		rect = m_layout->find(name)->get_rect();
		text_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
		text_window->set_text(abbreviate_number(funds[i], *text_window->get_font(), text_window->get_width()));
		text_window->set_center_horizontal();

		std::string text;

		name = format_string("%s_earned", k_material_keyword[i]);
		rect = m_layout->find(name)->get_rect();
		text_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
		text = format_string("%s/%s", abbreviate_number(income[i], *text_window->get_font(), text_window->get_width()).c_str(),
                       k_text_day.c_str());
		text_window->set_text(text);
		text_window->set_center_horizontal();
	}

	t_help_block const& help = get_help_block("kingdom_overview");
	t_button*           button;

	button = create_blacksmith_button("army_list", m_layout, this);
	button->set_click_handler(bound_handler(*this, &t_kingdom_overview_window::army_list_click));
	set_help(button, help, "army_list");
	button = create_blacksmith_button("hero_list", m_layout, this);
	button->set_click_handler(bound_handler(*this, &t_kingdom_overview_window::hero_list_click));
	set_help(button, help, "hero_list");
	button = create_blacksmith_button("town_list", m_layout, this);
	button->set_click_handler(bound_handler(*this, &t_kingdom_overview_window::town_list_click));
	set_help(button, help, "town_list");
	rect = m_layout->find("close_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_kingdom_overview_window::close_click));
	set_help(button, help, "close");
	button->add_hotkey(t_key_event(k_key_enter));
	rect = m_layout->find("scrollbar")->get_rect();
	m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), this, 0, 0, true);
	m_scrollbar->set_position(0);
	m_scrollbar->set_limits(0, 0);
	create_army_list_screen();
	create_hero_list_screen();
	create_town_list_screen();
	town_list_click(NULL);
}

void t_kingdom_overview_window::create_army_list_screen()
{
	t_screen_rect         rect = m_layout->find("views")->get_rect();
	t_bitmap_layer const* layer;
	i32                   i;

	m_army_layout = k_kingdom_overview_army_list_bitmaps.get();
	m_army_list_window = new t_window(rect, k_invisible, this);
	m_army_list_window->set_visible(false);
	m_first_visible_army = 0;
	m_selected_army = 0;

	t_army_array&  armies = *m_player->get_armies();
	t_screen_point point(0, 0);

	for (i = 0; i < armies.size(); i++)
	{
		t_army* army = armies[i];

		create_army_frame(army, i);
	}
	layer = m_army_layout->find("army_frame_highlight");
	m_army_highlight = new t_bitmap_layer_window(layer, t_screen_point(0, 0), m_army_list_window);
}

// One row of the army list: the leader's portrait, the seven creature slots, in which stacks
// can be dragged only if the player may act now, and a small map of the army's level with a
// marker on its tile. Every row is made at the place of "army_1". Portrait and small map share
// the click that selects the army; only the portrait has a double click.
void t_kingdom_overview_window::create_army_frame(t_army* army, i32 index)
{
	t_screen_point         origin(0, 0);
	t_creature_array&      creatures = army->get_creatures();
	t_creature_stack&      leader = creatures.get_leader();
	t_screen_rect          portrait_rect = m_army_layout->find("portrait")->get_rect();
	t_handler_1<t_button*> handler;
	t_screen_rect          rect = m_army_layout->find("army_1")->get_rect();
	t_window*              frame = new t_window(rect, k_invisible, m_army_list_window);

	m_army_frames.push_back(frame);
	create_army_leader_frame(frame, army);

	t_bitmap_layer const* layer = m_army_layout->find("army_leader");
	t_window*             image = new t_bitmap_layer_window(layer, origin, frame);
	t_button*             button = new t_button(portrait_rect.top_left(), frame);

	layer = leader.get_portrait(k_small_portrait_size, false);
	image = new t_bitmap_layer_window(layer, origin, button);
	image->set_help_balloon_text(leader.get_name(false));
	button->set_released_image(image);
	handler = add_2nd_argument(
		add_2nd_argument(bound_handler(*this, &t_kingdom_overview_window::army_leader_clicked), army), index);
	button->set_click_handler(handler);
	button->set_double_click_handler(
		add_2nd_argument(bound_handler(*this, &t_kingdom_overview_window::army_leader_double_clicked), army));
	button->enable(true);
	button->update_size();
	layer = m_army_layout->find("frame");
	image = new t_bitmap_layer_window(layer, origin, frame);
	layer = m_army_layout->find("ring_background");
	image = new t_bitmap_layer_window(layer, origin, frame);
	rect = m_army_layout->find("garrison_rings")->get_rect();

	t_creature_array_window* creature_window = new t_creature_array_window(
		rect.top_left(), &creatures, t_creature_array_window::k_layout_single, 0, frame, m_frame, false);

	creature_window->set_allow_drags(m_frame->can_act());

	t_bitmap_layer* marker = m_army_layout->find("marker");

	rect = marker->get_rect();
	marker->offset(-rect.top_left());

	t_adventure_map*     map = m_frame->get_map();
	t_level_map_point_2d position = army->get_position();

	rect = m_army_layout->find("map")->get_rect();
	button = new t_button(rect.top_left(), frame);
	rect -= rect.top_left();

	t_center_map_window* map_window = new t_center_map_window(*map, rect, m_adventure_map_window, button);

	map_window->set_view_level(position.level);
	button->set_released_image(map_window);
	button->set_click_handler(handler);
	button->enable(true);
	button->update_size();

	origin = map_window->get_tile_rect(position).top_left();
	image = new t_bitmap_layer_window(marker, origin, map_window);
}

// Shows the part of the image of a bar that the value makes of the maximum.
static void set_bar_height(i32 value, i32 maximum, t_window* bar, t_window* image, t_window* window)
{
	i32           height = image->get_height();
	i32           bar_height = value * height / maximum;
	t_screen_rect rect = bar->get_screen_rect();

	if (bar_height > height)
		bar_height = height;
	rect.top = rect.bottom - bar_height;
	bar->move_screen_rect(rect, false);
}

void t_kingdom_overview_window::create_army_leader_frame(t_window* frame, t_army* army)
{
	t_creature_array& creatures = army->get_creatures();
	t_creature_stack& leader = creatures.get_leader();
	t_hero*           hero = leader.get_hero(); // Never read
	t_screen_rect     rect;
	t_screen_point    origin(0, 0);
	t_screen_point    position; // Unused
	i32               value = army->get_movement();

	if (value < army->get_next_step_cost())
		value = 0;

	t_bitmap_layer const* layer = m_army_layout->find("move_bar");

	rect = layer->get_rect();

	t_window* window = new t_window(rect, k_transparent, frame);
	t_window* bar = new t_window(rect - rect.top_left(), k_invisible, window);
	t_window* image = new t_bitmap_layer_window(layer, origin, bar, false);

	set_bar_height(value, k_full_bar_movement, bar, image, window);

	// The bar shows how strong the army is, by the experience that it is worth, on a logarithmic
	// scale from 100 to 18000.
	//
	//     experience    100     366    1342    4914   18000
	//                    |-------|-------|-------|-------|
	//     bar          empty    1/4     1/2     3/4     full
	value = army->get_creatures().get_experience_value();
	value = (log(value) - log(100.0)) * 1000.0;
	i32 maximum = (log(18000.0) - log(100.0)) * 1000.0;

	t_bitmap_layer const* experience_layer = m_army_layout->find("mana_bar");

	rect = experience_layer->get_rect();

	window = new t_window(rect, k_transparent, frame);

	t_window* experience_bar = new t_window(rect - rect.top_left(), k_invisible, window);
	t_window* experience_image = new t_bitmap_layer_window(experience_layer, origin, experience_bar, false);

	set_bar_height(value, maximum, experience_bar, experience_image, window);
}

void t_kingdom_overview_window::clear_army_list()
{
	m_army_list_window->close();
	m_army_list_window = NULL;
	m_army_highlight = NULL;
	m_army_frames.clear();
}

// Retail bug: the frame around the selected army stays where it is when the list moves.
void t_kingdom_overview_window::show_army_list_screen(i32 position)
{
	t_screen_point point(0, 0);

	if (position > m_army_frames.size())
		return;
	m_army_list_window->set_visible(true);
	m_first_visible_army = position;

	std::string name;
	i32         count = 0;

	for (i32 i = 0; i < m_army_frames.size(); i++)
	{
		if (i >= position && count < k_visible_armies)
		{
			name = format_string("army_%d", count + 1);
			point = m_army_layout->find(name)->get_rect().top_left();
			m_army_frames[i]->move(point);
			m_army_frames[i]->set_visible(true);
			count++;
		}
		else
			m_army_frames[i]->set_visible(false);
	}
#if HOMM4_FIX_BUGS
	// The frame of the selection goes with its army, and is hidden while the army is out of sight.
	if (m_army_highlight != 0)
	{
		i32 row = m_selected_army - position;

		if (row >= 0 && row < k_visible_armies && m_selected_army < m_army_frames.size())
		{
			t_screen_point offset = m_army_layout->find("army_frame_highlight")->get_rect().top_left()
			                      - m_army_layout->find("army_1")->get_rect().top_left();

			offset += m_army_layout->find(format_string("army_%d", row + 1))->get_rect().top_left();
			m_army_highlight->move(offset);
			m_army_highlight->set_visible(true);
		}
		else
			m_army_highlight->set_visible(false);
	}
#endif

	i32 limit = 0;

	if (m_army_frames.size() > k_visible_armies)
	{
		limit = m_army_frames.size() - k_visible_armies;
		m_scrollbar->set_handler(bound_handler(*this, &t_kingdom_overview_window::army_list_scrollbar_move));
		m_scrollbar->set_limits(0, limit);
		m_scrollbar->set_visible(true);
	}
#if HOMM4_FIX_BUGS
	else
	{
		// The scrollbar belongs to this list now, also while it is not shown.
		m_scrollbar->set_handler(bound_handler(*this, &t_kingdom_overview_window::army_list_scrollbar_move));
		m_scrollbar->set_limits(0, 0);
		m_scrollbar->set_visible(false);
	}
#else
	else
		m_scrollbar->set_visible(false);
#endif
}

void t_kingdom_overview_window::hide_army_list_screen()
{
	m_army_list_window->set_visible(false);
}

void t_kingdom_overview_window::army_list_scrollbar_move(t_scrollbar* scrollbar, i32 position)
{
	show_army_list_screen(position);
}

// Retail bug: the click on the first hero at the end also moves the map to that hero. So the map
// stands elsewhere after the window has been opened and closed.
void t_kingdom_overview_window::create_hero_list_screen()
{
	t_screen_rect          rect = m_layout->find("views")->get_rect();
	t_screen_point         origin(0, 0);
	t_help_block const&    help = get_help_block("army_screen");
	t_help_block const&    shared_help = get_help_block("shared");
	t_bitmap_layer const*  layer;
	t_bitmap_layer_window* icon;
	t_button*              button;

	m_hero_layout = k_kingdom_overview_hero_list_bitmaps.get();
	m_hero_list_window = new t_window(rect, k_invisible, this);
	m_hero_list_window->set_visible(false);
	m_first_visible_hero = 0;
	m_selected_hero = 0;
	layer = m_hero_layout->find("background");
	m_hero_background = new t_bitmap_layer_window(layer, origin, m_hero_list_window);
	create_skill_frames();
	layer = m_hero_layout->find("skill_frame");
	icon = new t_bitmap_layer_window(layer, origin, m_hero_list_window);
	layer = m_hero_layout->find("melee");
	icon = new t_bitmap_layer_window(layer, origin, m_hero_list_window);
	set_help(icon, shared_help, "damage");
	rect = m_hero_layout->find("damage_text")->get_rect();
	m_damage_text = new t_text_window(get_font(rect.height()), rect, m_hero_list_window, "", t_pixel_24(0, 0, 0));
	m_damage_text->set_center_horizontal();
	layer = m_hero_layout->find("hit_points");
	icon = new t_bitmap_layer_window(layer, origin, m_hero_list_window);
	set_help(icon, shared_help, "hit_points");
	rect = m_hero_layout->find("health_text")->get_rect();
	m_hit_points_text = new t_text_window(get_font(rect.height()), rect, m_hero_list_window, "", t_pixel_24(0, 0, 0));
	m_hit_points_text->set_center_horizontal();
	layer = m_hero_layout->find("spell_points");
	icon = new t_bitmap_layer_window(layer, origin, m_hero_list_window);
	set_help(icon, shared_help, "spell_points");
	rect = m_hero_layout->find("spell_points_text")->get_rect();
	m_spell_points_text = new t_text_window(get_font(rect.height()), rect, m_hero_list_window, "", t_pixel_24(0, 0, 0));
	m_spell_points_text->set_center_horizontal();
	layer = m_hero_layout->find("experience");
	m_experience_icon = new t_bitmap_layer_window(layer, origin, m_hero_list_window);
	set_help(m_experience_icon, shared_help, "experience");
	rect = m_hero_layout->find("experience_text")->get_rect();
	m_experience_text = new t_text_window(get_font(rect.height()), rect, m_hero_list_window, "", t_pixel_24(0, 0, 0));
	m_experience_text->set_center_horizontal();
	layer = m_hero_layout->find("speed");
	icon = new t_bitmap_layer_window(layer, origin, m_hero_list_window);
	set_help(icon, shared_help, "speed");
	rect = m_hero_layout->find("speed_text")->get_rect();
	m_speed_text = new t_text_window(get_font(rect.height()), rect, m_hero_list_window, "", t_pixel_24(0, 0, 0));
	m_speed_text->set_center_horizontal();
	layer = m_hero_layout->find("move");
	icon = new t_bitmap_layer_window(layer, origin, m_hero_list_window);
	set_help(icon, shared_help, "movement");
	rect = m_hero_layout->find("movement_text")->get_rect();
	m_movement_text = new t_text_window(get_font(rect.height()), rect, m_hero_list_window, "", t_pixel_24(0, 0, 0));
	m_movement_text->set_center_horizontal();
	rect = m_hero_layout->find("luck")->get_rect();
	m_luck_window = new t_luck_icon_window(rect, m_hero_list_window);
	rect = m_hero_layout->find("luck_text")->get_rect();
	m_luck_text = new t_text_window(get_font(rect.height()), rect, m_hero_list_window, "", t_pixel_24(0, 0, 0));
	m_luck_text->set_center_horizontal();
	rect = m_hero_layout->find("morale")->get_rect();
	m_morale_window = new t_morale_icon_window(rect, m_hero_list_window);
	rect = m_hero_layout->find("morale_text")->get_rect();
	m_morale_text = new t_text_window(get_font(rect.height()), rect, m_hero_list_window, "", t_pixel_24(0, 0, 0));
	m_morale_text->set_center_horizontal();
	button = create_blacksmith_button("bio", m_hero_layout, m_hero_list_window);
	button->set_click_handler(bound_handler(*this, &t_kingdom_overview_window::hero_bio_clicked));
	set_help(button, help, "biography");
	button = create_blacksmith_button("spellbook", m_hero_layout, m_hero_list_window);
	button->set_click_handler(bound_handler(*this, &t_kingdom_overview_window::hero_spellbook_clicked));
	set_help(button, help, "spellbook");

	t_army_array&  armies = *m_player->get_armies();
	t_screen_point point(0, 0);
	i32            index = 0;
	i32            i;
	i32            slot;
	t_hero*        hero;

	for (i = 0; i < armies.size(); i++)
	{
		t_army*           army = armies[i];
		t_creature_array& creatures = army->get_creatures();

		for (slot = 0; slot < t_creature_array::k_size; slot++)
		{
			hero = creatures[slot].get_hero();
			if (hero == NULL)
				continue;
			m_heroes.push_back(hero);
			m_hero_armies.push_back(army);

			t_level_map_point_2d position = army->get_position();

			create_hero_frame(hero, position, index);
			index++;
		}
	}

	t_town_list*          towns = m_player->get_towns();
	t_town_list::iterator town;

	for (town = towns->begin(); town != towns->end(); ++town)
	{
		t_creature_array& creatures = (*town)->get_garrison();

		for (slot = 0; slot < t_creature_array::k_size; slot++)
		{
			hero = creatures[slot].get_hero();
			if (hero == NULL)
				continue;
			m_heroes.push_back(hero);
			m_hero_armies.push_back(&creatures);

			t_level_map_point_2d position = (*town)->get_position();

			create_hero_frame(hero, position, index);
			index++;
		}
	}

	t_player::t_garrison_list const&          garrisons = m_player->get_garrisons();
	t_player::t_garrison_list::const_iterator garrison;

	for (garrison = garrisons.begin(); garrison != garrisons.end(); garrison++)
	{
		t_creature_array& creatures = (*garrison)->get_garrison();

		for (slot = 0; slot < t_creature_array::k_size; slot++)
		{
			hero = creatures[slot].get_hero();
			if (hero == NULL)
				continue;
			m_heroes.push_back(hero);
			m_hero_armies.push_back(&creatures);

			t_level_map_point_2d position = (*garrison)->get_position();

			create_hero_frame(hero, position, index);
			index++;
		}
	}

	t_caravan_set const&          caravans = m_player->get_caravans();
	t_caravan_set::const_iterator caravan;

	for (caravan = caravans.begin(); caravan != caravans.end(); caravan++)
	{
		t_creature_array& creatures = **caravan;

		for (slot = 0; slot < t_creature_array::k_size; slot++)
		{
			hero = creatures[slot].get_hero();
			if (hero == NULL)
				continue;
			m_heroes.push_back(hero);
			m_hero_armies.push_back(&creatures);

			t_level_map_point_2d position = t_level_map_point_2d(-1, -1, 0);

			if ((*caravan)->has_arrived())
				position = (*caravan)->get_destination()->get_position();
			create_hero_frame(hero, position, index);
			index++;
		}
	}
	if (index != 0)
		hero_portrait_clicked(NULL, 0);
}

// One row of the hero list, made at the place of "hero_1": the portrait with the biography on
// right click, the name and the hero's primary skills as icons of 52 pixels, as many as the
// layout has rows for. The toggle button around the portrait only shows the selection and takes
// no clicks. The position passed in is kept beside the row.
void t_kingdom_overview_window::create_hero_frame(t_hero* hero, t_level_map_point_2d position, i32 index)
{
	t_screen_rect         portrait_rect = m_hero_layout->find("hero_portrait")->get_rect();
	t_screen_rect         rect = m_hero_layout->find("hero_1")->get_rect();
	t_screen_point        origin(0, 0);
	t_screen_point        point(0, 0);
	t_window*             frame = new t_window(rect, k_invisible, m_hero_list_window);
	t_button*             button = new t_button(portrait_rect.top_left(), frame);
	t_toggle_button*      toggle_button;
	t_bitmap_layer const* layer;
	t_window*             image;
	t_text_window*        text_window;
	i32                   count;
	i32                   i;

	button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_kingdom_overview_window::hero_portrait_clicked), index));
	button->set_double_click_handler(
		add_2nd_argument(bound_handler(*this, &t_kingdom_overview_window::hero_portrait_double_clicked), index));
	button->set_right_click_text(hero->get_biography());
	layer = hero->get_portrait(k_small_portrait_size, false);
	image = new t_bitmap_layer_window(layer, origin, button);
	button->set_released_image(image);
	button->enable(true);
	button->update_size();
	button->set_help_balloon_text(hero->get_name(false));
	layer = m_hero_layout->find("portrait_released");
	rect = layer->get_rect();
	toggle_button = new t_toggle_button(rect.top_left(), frame, false);
	image = new t_bitmap_layer_window(layer, -rect.top_left(), toggle_button);
	toggle_button->set_released_image(image);
	layer = m_hero_layout->find("portrait_pressed");
	image = new t_bitmap_layer_window(layer, -rect.top_left(), toggle_button);
	toggle_button->set_pressed_image(image);
	toggle_button->enable(false);
	m_portrait_buttons.push_back(toggle_button);
	m_hero_frames.push_back(frame);
	m_hero_positions.push_back(position);
	layer = m_hero_layout->find("name_scroll");
	image = new t_bitmap_layer_window(layer, origin, frame);
	layer = m_hero_layout->find("primary_skills_background");
	image = new t_bitmap_layer_window(layer, origin, frame);
	rect = m_hero_layout->find("hero_text")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, frame, hero->get_name(false), t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();

	std::vector<t_skill> skills = hero->get_primary_skills();

	count = skills.size();
	if (count > k_skill_rows)
		count = k_skill_rows;
	for (i = 0; i < count; i++)
	{
		point = m_hero_layout->find(format_string("primary_%i", i + 1))->get_rect().top_left();
		rect = t_screen_rect(0, 0, k_skill_icon_size, k_skill_icon_size);
		rect += point;

		t_skill_icon* icon = new t_skill_icon(rect, frame);

		icon->set_skill(skills[i]);
	}
	layer = m_hero_layout->find("mini_skill_frame");
	image = new t_bitmap_layer_window(layer, origin, frame);
}

void t_kingdom_overview_window::create_skill_frames()
{
	t_screen_rect  rect;
	std::string    name;
	t_screen_point origin(0, 0);
	i32            columns[k_skill_columns];
	i32            rows[k_skill_rows];
	i32            row;
	i32            column;

	rect = m_hero_layout->find("skill_1")->get_rect();
	columns[0] = rect.left;
	rows[0] = rect.top;
	origin = rect.top_left();
	rect -= rect.top_left();
	for (column = 1; column < k_skill_columns; column++)
	{
		name = format_string("skill_%i", column + 1);
		columns[column] = m_hero_layout->find(name)->get_rect().left;
	}
	for (row = 1; row < k_skill_rows; row++)
	{
		name = format_string("skill_row_%i", row + 1);
		rows[row] = m_hero_layout->find(name)->get_rect().top;
	}
	for (row = 0; row < k_skill_rows; row++)
	{
		for (column = 0; column < k_skill_columns; column++)
		{
			t_screen_point point(columns[column], rows[row]);

			m_skill_icons[row][column] = new t_skill_icon(t_skill(), rect + point, m_hero_list_window);
		}
	}
}

void t_kingdom_overview_window::clear_hero_list()
{
	i32 row;
	i32 column;

	m_hero_list_window->close();
	m_hero_list_window = NULL;
	m_damage_text = NULL;
	m_hit_points_text = NULL;
	m_spell_points_text = NULL;
	m_experience_text = NULL;
	m_speed_text = NULL;
	m_movement_text = NULL;
	m_luck_window = NULL;
	m_luck_text = NULL;
	m_morale_window = NULL;
	m_morale_text = NULL;
	m_heroes.clear();
	m_hero_armies.clear();
	m_portrait_buttons.clear();
	m_hero_frames.clear();
	m_hero_positions.clear();
	for (row = 0; row < k_skill_rows; row++)
	{
		for (column = 0; column < k_skill_columns; column++)
			m_skill_icons[row][column] = NULL;
	}
}

void t_kingdom_overview_window::show_skill_frames(t_hero const* hero)
{
	i32          counts[k_skill_rows];
	i32          rows[k_primary_skill_count];
	i32          row;
	i32          column;
	t_skill_type type;

	memset(counts, 0, sizeof(counts));
	for (type = t_skill_type(0); type < k_primary_skill_count; enum_incr(type))
		rows[type] = -1;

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
			rows[primary] = row_count;
			counts[row_count] = 0;
			row_count++;
		}
		row = rows[primary];
		column = counts[row]++;
		if (column >= k_skill_columns)
			continue;
		m_skill_icons[row][column]->set_skill(t_skill(type, mastery));
		m_skill_icons[row][column]->set_visible(true);
	}
	for (row = 0; row < k_skill_rows; row++)
	{
		for (column = counts[row]; column < k_skill_columns; column++)
			m_skill_icons[row][column]->set_visible(false);
	}
}

// Retail bug: a player without heroes keeps the scrollbar of the list that was open before, and it
// still moves that list.
void t_kingdom_overview_window::show_hero_list_screen(i32 position)
{
	t_screen_point point(0, 0);

	if (position > m_hero_frames.size())
		return;
	if (m_heroes.size() == 0)
		return;
	m_hero_list_window->set_visible(true);
	m_first_visible_hero = position;

	std::string name;
	i32         count = 0;

	for (i32 i = 0; i < m_hero_frames.size(); i++)
	{
		if (i >= position && count < k_visible_heroes)
		{
			name = format_string("hero_%d", count + 1);
			point = m_hero_layout->find(name)->get_rect().top_left();
			m_hero_frames[i]->move(point);
			m_hero_frames[i]->set_visible(true);
			count++;
		}
		else
			m_hero_frames[i]->set_visible(false);
	}

	i32 limit = 0;

	if (m_hero_frames.size() > k_visible_heroes)
	{
		limit = m_hero_frames.size() - k_visible_heroes;
		m_scrollbar->set_handler(bound_handler(*this, &t_kingdom_overview_window::hero_list_scrollbar_move));
		m_scrollbar->set_limits(0, limit);
		m_scrollbar->set_visible(true);
	}
#if HOMM4_FIX_BUGS
	else
	{
		// The scrollbar belongs to this list now, also while it is not shown.
		m_scrollbar->set_handler(bound_handler(*this, &t_kingdom_overview_window::hero_list_scrollbar_move));
		m_scrollbar->set_limits(0, 0);
		m_scrollbar->set_visible(false);
	}
#else
	else
		m_scrollbar->set_visible(false);
#endif
}

void t_kingdom_overview_window::display_hero_stats(t_hero const* hero, t_creature_array* army)
{
	std::string text;
	bool        is_ranged = hero->has_ability(k_ability_ranged);
	i32         artifact_damage = get_artifact_damage(*hero, is_ranged);

	// Retail bug: the damage is that of a hero of level 0 or 1, for a flag is taken for the level.
#if HOMM4_FIX_BUGS
	i32 damage_low = hero->get_damage_low() + artifact_damage;
	i32 damage_high = hero->get_damage_high() + artifact_damage;
#else
	i32 damage_low = hero->get_damage_low(is_ranged) + artifact_damage;
	i32 damage_high = hero->get_damage_high(is_ranged) + artifact_damage;
#endif

	m_damage_text->set_text(format_string("%i-%i", damage_low, damage_high));
	if (hero->get_wounds() > 0)
		text = format_string("%i\n(%i)", hero->get_hit_points() - hero->get_wounds(), hero->get_hit_points());
	else
		text = format_string("%i", hero->get_hit_points());
	m_hit_points_text->set_text(text);
	m_spell_points_text->set_text(format_string("%i", hero->get_spell_points()));
	// Retail bug: shows what the hero is worth to an enemy, 100 for each level and 100 more, where
	// the other windows show the experience.
#if HOMM4_FIX_BUGS
	m_experience_text->set_text(format_string("%i", hero->get_experience()));
#else
	m_experience_text->set_text(format_string("%i", hero->get_experience_value(k_whole_stack)));
#endif

	std::string help;
	i32         needed_experience = hero->get_experience_needed_for_next_level();

	if (needed_experience != 0)
		help = replace_keywords(get_element_help("shared", "show_experience"), "%amount",
                          format_string("%d", needed_experience));
	else
		help = get_element_help("shared", "show_experience_full");
	m_experience_icon->set_right_click_text(help);
	m_speed_text->set_text(format_string("%i", hero->get_speed()));
	if (army != NULL)
	{
		i32 max_movement = army->get_max_movement(*hero) / 100;
		i32 movement = army->get_movement(*hero) / 100;

		m_movement_text->set_text(format_string("%i\n(%i)", movement, max_movement));
	}
	else
		m_movement_text->set_text("");

	i32 luck = hero->get_luck();

	m_luck_text->set_text(format_string("%i", luck));
	m_luck_window->set_value(luck);

	i32 morale;

	if (army != NULL)
		morale = hero->get_morale(*army);
	else
		morale = 0;
	m_morale_text->set_text(format_string("%i", morale));
	m_morale_window->set_value(morale);
}

void t_kingdom_overview_window::hide_hero_list_screen()
{
	m_hero_list_window->set_visible(false);
}

void t_kingdom_overview_window::hero_list_scrollbar_move(t_scrollbar* scrollbar, i32 position)
{
	show_hero_list_screen(position);
}

void t_kingdom_overview_window::create_town_list_screen()
{
	t_screen_rect  rect = m_layout->find("views")->get_rect();
	t_screen_point point(0, 0);
	i32            i;

	m_town_layout = k_kingdom_overview_town_list_bitmaps.get();
	m_town_list_window = new t_window(rect, k_invisible, this);
	m_town_list_window->set_visible(false);
	m_first_visible_town = 0;

	t_town_list& towns = *m_player->get_towns();

	for (i = 0; i < towns.size(); i++)
	{
		t_town* town = towns[i];

		create_town_frame(town);
	}
}

void t_kingdom_overview_window::create_town_frame(t_town* town)
{
	t_screen_point origin(0, 0);
	t_screen_point point(0, 0);
	t_screen_rect  rect = m_town_layout->find("town_1")->get_rect();
	t_window*      frame = new t_window(rect, k_invisible, m_town_list_window);

	m_town_frames.push_back(frame);

	t_cached_ptr<t_bitmap_group> bitmaps = g_town_list_bitmaps.get();
	t_adv_object_list_image      image(t_adv_object_list_image::k_mode_small);
	t_adventure_map*             map = m_frame->get_map();
	t_bitmap_layer const*        layer;
	t_window*                    window;
	t_button*                    button;
	t_text_window*               text_window;
	t_town_building              building;
	t_level_map_point_2d         position;

	image.set_town(town);

	point = bitmaps->find("town")->get_rect().top_left();
	button = new t_button(point, frame);

	t_buffer_window* picture = new t_buffer_window(origin, button);

	picture->set_bitmap(image.get_bitmap());
	picture->set_help_balloon_text(town->get_name());
	button->set_released_image(picture);
	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_kingdom_overview_window::town_image_clicked), town));
	button->set_double_click_handler(
		add_2nd_argument(bound_handler(*this, &t_kingdom_overview_window::town_image_double_clicked), town));
	button->enable(true);
	button->update_size();

	// Never read: the call is there.
	position = town->get_position();
	rect = bitmaps->find("map")->get_rect();
	point = rect.top_left();
	button = new t_button(origin + point, frame);

	t_micro_map_window* map_window = new t_micro_map_window(t_screen_point(0, 0), button);

	map_window->set_renderer(
		&image.get_map_renderer(*map, map->get_local_player().get_team(), rect.size(), g_town_marker.get()));
	map_window->set_help_balloon_text(town->get_name());
	button->set_released_image(map_window);
	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_kingdom_overview_window::town_image_clicked), town));
	button->enable(true);
	button->update_size();
	point = m_town_layout->find("town_list")->get_rect().top_left();
	layer = bitmaps->find("frame");
	window = new t_bitmap_layer_window(layer, point, frame);
	layer = m_town_layout->find("gold");
	window = new t_bitmap_layer_window(layer, origin, frame);
	window->set_help_balloon_text(k_text_gold);
	layer = m_town_layout->find("gold_scroll");
	window = new t_bitmap_layer_window(layer, origin, frame);

	std::string text;

	i32 gold = town->get_gold_production();

	text = format_string("%d", gold);
	rect = m_town_layout->find("gold_text")->get_rect();
	text_window = new t_text_window(get_font(18), rect, frame, text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	layer = m_town_layout->find("garrison_scroll");
	window = new t_bitmap_layer_window(layer, origin, frame);
	rect = m_town_layout->find("garrison_text")->get_rect();
	text_window = new t_text_window(get_font(rect.height() / 2), rect, frame, k_text_garrison, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_center_vertical();
	layer = m_town_layout->find("ring_background");
	window = new t_bitmap_layer_window(layer, origin, frame);

	t_creature_array& garrison = town->get_garrison(); // Never read

	rect = m_town_layout->find("garrison_rings")->get_rect();

	t_creature_array_window* creature_window = new t_creature_array_window(
		rect.top_left(), &town->get_garrison(), t_creature_array_window::k_layout_single, 0, frame, m_frame, false);

	creature_window->set_allow_drags(m_frame->can_act());
	layer = m_town_layout->find("hire_scroll");
	window = new t_bitmap_layer_window(layer, origin, frame);
	rect = m_town_layout->find("hire_text")->get_rect();
	text_window = new t_text_window(get_font(rect.height() / 2), rect, frame, k_text_hire, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_center_vertical();

	std::vector<t_creature_type> creatures;
	t_town_type                  type = town->get_type();

	for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
	{
		if (!town->has(building))
			continue;

		t_building_traits const& traits = get_traits(type, building);

		creatures.push_back(traits.creature);
	}
	rect = m_town_layout->find("hire_rings")->get_rect();
	window = new t_town_creature_window(rect.top_left(), creatures, frame);
}

void t_kingdom_overview_window::clear_town_list()
{
	m_town_list_window->close();
	m_town_list_window = NULL;
	m_town_frames.clear();
}

void t_kingdom_overview_window::show_town_list_screen(i32 position)
{
	t_screen_point point(0, 0);

	if (position > m_town_frames.size())
		return;
	m_town_list_window->set_visible(true);
	m_first_visible_town = position;

	std::string name;
	i32         count = 0;

	for (i32 i = 0; i < m_town_frames.size(); i++)
	{
		if (i >= position && count < k_visible_towns)
		{
			name = format_string("town_%d", count + 1);
			point = m_town_layout->find(name)->get_rect().top_left();
			m_town_frames[i]->move(point);
			m_town_frames[i]->set_visible(true);
			count++;
		}
		else
			m_town_frames[i]->set_visible(false);
	}

	i32 limit = 0;

	if (m_town_frames.size() > k_visible_towns)
	{
		limit = m_town_frames.size() - k_visible_towns;
		m_scrollbar->set_handler(bound_handler(*this, &t_kingdom_overview_window::town_list_scrollbar_move));
		m_scrollbar->set_limits(0, limit);
		m_scrollbar->set_visible(true);
	}
#if HOMM4_FIX_BUGS
	else
	{
		// The scrollbar belongs to this list now, also while it is not shown.
		m_scrollbar->set_handler(bound_handler(*this, &t_kingdom_overview_window::town_list_scrollbar_move));
		m_scrollbar->set_limits(0, 0);
		m_scrollbar->set_visible(false);
	}
#else
	else
		m_scrollbar->set_visible(false);
#endif
}

void t_kingdom_overview_window::town_list_scrollbar_move(t_scrollbar* scrollbar, i32 position)
{
	show_town_list_screen(position);
}

void t_kingdom_overview_window::hide_town_list_screen()
{
	m_town_list_window->set_visible(false);
}

// Retail bug: a list that needs no scrollbar leaves the handler of the list before in it. If that
// one was scrolled down, set_position(0) calls the handler, which shows the old list again, over
// the new one. The same in the two functions below.
void t_kingdom_overview_window::hero_list_click(t_button* button)
{
	hide_army_list_screen();
	hide_town_list_screen();
	show_hero_list_screen(0);
	m_scrollbar->set_position(0);
}

void t_kingdom_overview_window::army_list_click(t_button* button)
{
	hide_hero_list_screen();
	hide_town_list_screen();
	show_army_list_screen(0);
	m_scrollbar->set_position(0);
}

void t_kingdom_overview_window::town_list_click(t_button* button)
{
	hide_army_list_screen();
	hide_hero_list_screen();
	show_town_list_screen(0);
	m_scrollbar->set_position(0);
}

void t_kingdom_overview_window::hero_bio_clicked(t_button* button)
{
	t_hero* hero = m_heroes[m_selected_hero];

	ok_dialog(hero->get_biography(), true, "", true);
}

void t_kingdom_overview_window::hero_spellbook_clicked(t_button* button)
{
	t_hero* hero = m_heroes[m_selected_hero];

	if (hero == NULL || !hero->can_cast_spells())
		return;

	t_counted_ptr<t_spellbook_window> window;
	t_cached_grail_data_source        grail_data(m_hero_armies[m_selected_hero]->get_grail_data());

	window = new t_spellbook_window(hero, this, m_frame, grail_data, t_spellbook_window::k_open_all_spells);
	if (window->run_modal() == t_spellbook_window::k_result_close)
		return;
}

void t_kingdom_overview_window::town_image_clicked(t_button* button, t_town* town)
{
	t_level_map_point_2d position = town->get_position();
	t_adventure_map*     map = m_frame->get_map();
	t_screen_point       point = map->get_screen_point(position);

	m_frame->set_view_level(position.level);
	m_adventure_map_window->center_view(point);
}

void t_kingdom_overview_window::town_image_double_clicked(t_button* button, t_town* town)
{
	if (town == NULL)
		return;
	close();

	t_adventure_map_window*      map_window = m_frame->get_map_window();
	t_counted_ptr<t_town_window> window(new t_town_window(town, NULL, m_frame));

	map_window->enable_animation(false);
	window->run_modal();
	map_window->enable_animation(show_adventure_animations());
	m_frame->update();
	window->trigger_temporary_army_events();
}

void t_kingdom_overview_window::army_leader_clicked(t_button* button, t_army* army, i32 index)
{
	t_level_map_point_2d position = army->get_position();
	t_adventure_map*     map = m_frame->get_map();
	t_screen_point       point = map->get_screen_point(position);

	m_frame->set_view_level(position.level);
	m_adventure_map_window->center_view(point);
	m_selected_army = index;

	t_screen_point offset = m_army_layout->find("army_frame_highlight")->get_rect().top_left()
	                      - m_army_layout->find("army_1")->get_rect().top_left();

	i32 row = index - m_first_visible_army;

	offset += m_army_layout->find(format_string("army_%d", row + 1))->get_rect().top_left();
	m_army_highlight->move(offset);
}

void t_kingdom_overview_window::army_leader_double_clicked(t_button* button, t_army* army)
{
	m_frame->select_army(army);
	close_click(button);
}

void t_kingdom_overview_window::hero_portrait_clicked(t_button* button, i32 index)
{
	t_creature_array* army = m_hero_armies[index];
	t_hero*           hero = m_heroes[index];
	i32               i;

	m_selected_hero = index;

	t_adventure_map* map = m_frame->get_map();

#if HOMM4_FIX_BUGS
	// Only a click of the player moves the map, not the choice of a hero that the window makes.
	if (button != 0 && m_hero_positions[index].row != -1 && m_hero_positions[index].column != -1)
#else
	if (m_hero_positions[index].row != -1 && m_hero_positions[index].column != -1)
#endif
	{
		t_screen_point point = map->get_screen_point(m_hero_positions[index]);

		m_frame->set_view_level(m_hero_positions[index].level);
		m_adventure_map_window->center_view(point);
	}
	for (i = 0; i < m_portrait_buttons.size(); i++)
		m_portrait_buttons[i]->set_pressed(false);
	m_portrait_buttons[index]->set_pressed(true);
	display_hero_stats(hero, army);
	show_skill_frames(hero);
}

void t_kingdom_overview_window::hero_portrait_double_clicked(t_button* button, i32 index)
{
	if (m_hero_armies[index]->select_on_map())
		close_click(button);
}

void t_kingdom_overview_window::close_click(t_button* button)
{
	t_counted_ptr<t_window> reference(this);

	close();
	m_frame->update();
}

void t_kingdom_overview_window::close_dialog()
{
	if (is_open())
		close_click(NULL);
}

// Retail bug: the selected army and the selected hero are taken by their old numbers, although the
// lists can be shorter now. And if the selected army is not among the five that the window shows,
// army_leader_clicked finds no place for its number, does not test for that, and the game crashes.
void t_kingdom_overview_window::on_armies_changed()
{
	if (!is_open())
		return;

	bool army_list_is_visible = m_army_list_window->is_visible();
	bool hero_list_is_visible = m_hero_list_window->is_visible();
	i32  first_visible_army = m_first_visible_army;
	i32  selected_army = m_selected_army;
	i32  first_visible_hero = m_first_visible_hero;
	i32  selected_hero = m_selected_hero;
	i32  position = m_scrollbar->get_position();

	clear_army_list();
	clear_hero_list();
	create_army_list_screen();
	create_hero_list_screen();
	if (army_list_is_visible)
	{
		if (first_visible_army > m_army_frames.size() - 1)
			first_visible_army = m_army_frames.size() - 1;
		show_army_list_screen(first_visible_army);
		if (position > m_army_frames.size() - k_visible_armies)
			position = m_army_frames.size() - k_visible_armies;
		m_scrollbar->set_position(position);
#if HOMM4_FIX_BUGS
		// The list can be shorter now, and the army must be one of those that are shown.
		if (m_army_frames.size() > 0 && m_player->get_armies()->size() > 0)
		{
			if (selected_army > static_cast<i32>(m_player->get_armies()->size()) - 1)
				selected_army = m_player->get_armies()->size() - 1;
			if (selected_army < m_first_visible_army || selected_army >= m_first_visible_army + k_visible_armies)
				selected_army = m_first_visible_army;
			if (selected_army >= 0 && selected_army < m_player->get_armies()->size())
				army_leader_clicked(0, (*m_player->get_armies())[selected_army], selected_army);
		}
#else
		if (m_army_frames.size() > 0)
			army_leader_clicked(NULL, (*m_player->get_armies())[selected_army], selected_army);
#endif
	}
	else if (hero_list_is_visible)
	{
		if (first_visible_hero > m_hero_frames.size() - 1)
			first_visible_hero = m_hero_frames.size() - 1;
		show_hero_list_screen(first_visible_hero);
		if (position > m_heroes.size() - k_visible_heroes)
			position = m_heroes.size() - k_visible_heroes;
		m_scrollbar->set_position(position);
#if HOMM4_FIX_BUGS
		if (selected_hero > static_cast<i32>(m_heroes.size()) - 1)
			selected_hero = m_heroes.size() - 1;
		if (selected_hero >= 0)
			hero_portrait_clicked(0, selected_hero);
#else
		hero_portrait_clicked(NULL, selected_hero);
#endif
	}

	t_window* modal_window = get_modal_window();

	if (modal_window->get_parent() == this)
		modal_window->move_to_front();
}

// Retail bug: takes the selected hero by its old number too.
void t_kingdom_overview_window::on_towns_changed()
{
	if (!is_open())
		return;

	bool town_list_is_visible = m_town_list_window->is_visible();
	bool hero_list_is_visible = m_hero_list_window->is_visible();
	i32  first_visible_town = m_first_visible_town;
	i32  first_visible_hero = m_first_visible_hero;
	i32  selected_hero = m_selected_hero;
	i32  position = m_scrollbar->get_position();

	clear_town_list();
	clear_hero_list();
	create_town_list_screen();
	create_hero_list_screen();
	if (town_list_is_visible)
	{
		if (first_visible_town > m_town_frames.size() - 1)
			first_visible_town = m_town_frames.size() - 1;
		show_town_list_screen(first_visible_town);
		if (position > m_town_frames.size() - k_visible_towns)
			position = m_town_frames.size() - k_visible_towns;
		m_scrollbar->set_position(position);
	}
	else if (hero_list_is_visible)
	{
		if (first_visible_hero > m_hero_frames.size() - 1)
			first_visible_hero = m_hero_frames.size() - 1;
		show_hero_list_screen(first_visible_hero);
		if (position > m_heroes.size() - k_visible_heroes)
			position = m_heroes.size() - k_visible_heroes;
		m_scrollbar->set_position(position);
#if HOMM4_FIX_BUGS
		if (selected_hero > static_cast<i32>(m_heroes.size()) - 1)
			selected_hero = m_heroes.size() - 1;
		if (selected_hero >= 0)
			hero_portrait_clicked(0, selected_hero);
#else
		hero_portrait_clicked(NULL, selected_hero);
#endif
	}

	t_window* modal_window = get_modal_window();

	if (modal_window->get_parent() == this)
		modal_window->move_to_front();
}
