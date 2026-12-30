#include "precompiled.h"

#include "adventure_map_window.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_object.h"
#include "adventure_path_finder.h"
#include "adventure_spell_targeter.h"
#include "animated_window.h"
#include "animation_cache.h"
#include "army.h"
#include "army_mover.h"
#include "bitmap_group_cache.h"
#include "convert_16_bit.h"
#include "dib_section.h"
#include "external_string.h"
#include "footprint.h"
#include "format_string.h"
#include "main_window.h"
#include "options.h"
#include "override_input_handler.h"
#include "owned_ptr.h"
#include "paint_surface.h"
#include "player.h"
#include "simple_dialog.h"
#include "terrain.h"

extern t_animation_cache const k_spell_cursor;

int const k_view_margin = 256;      // what is nearer to the edge of the window does not count as visible
int const k_minimum_view_size = 64; // that is left of a small window

DATA_AT(0x00a99458)
static t_bitmap_group_cache const k_boat_activate_cursor("cursor.boat_activate");
DATA_AT(0x00a99450)
static t_bitmap_group_cache const k_activate_cursor("cursor.activate");
DATA_AT(0x00a99448)
static t_bitmap_group_cache const k_anchor_cursor("cursor.anchor");
DATA_AT(0x00a99440)
static t_bitmap_group_cache const k_attack_cursor("cursor.attack");
DATA_AT(0x00a99438)
static t_bitmap_group_cache const k_boat_move_cursor("cursor.boat_move");
DATA_AT(0x00a99430)
static t_bitmap_group_cache const k_move_cursor("cursor.move");
DATA_AT(0x00a99428)
static t_bitmap_group_cache const k_exchange_cursor("cursor.exchange");

VA(0x004f4b60, 0x4c9)
t_adventure_map_window::t_adventure_map_window(t_screen_rect const& rect, t_adventure_frame* frame)
	: t_adventure_map_window_base(rect, frame, frame)
{
	m_dragging = false;
	enable_animation(show_adventure_animations());
	m_move_cursor.create(k_move_cursor.get());
	m_boat_move_cursor.create(k_boat_move_cursor.get());
	m_anchor_cursor.create(k_anchor_cursor.get());
	m_activate_cursor.create(k_activate_cursor.get());
	m_boat_activate_cursor.create(k_boat_activate_cursor.get());
	m_transfer_cursor.create(k_exchange_cursor.get());
	m_attack_cursor.create(k_attack_cursor.get());
	m_normal_cursor.window = frame->get_cursor(false);
	m_spell_animation = k_spell_cursor.get();

	t_screen_rect cursor_rect = m_spell_animation->get_rect();

	m_spell_cursor = new t_mouse_window(t_screen_point(0, 0));
	m_spell_cursor->set_visible(false);
	m_spell_cursor->set_hot_spot(cursor_rect.size() / 2);
	// the parent keeps it
	t_window* window = new t_animated_window(m_spell_animation, t_screen_point(0, 0), k_normal_animation_speed, m_spell_cursor);
	init(rect);
	t_map_renderer::move_view(t_screen_point(0, 0), t_screen_point(get_width(), get_height()));
	update_cursor();
}

VA(0x004f5160, 0x281)
t_adventure_map_window::~t_adventure_map_window()
{
	if (m_adventure_map != NULL)
		m_adventure_map->attach(NULL);
}

VA(0x004f53f0, 0x8d)
void t_adventure_map_window::paint(t_paint_surface& surface)
{
	update(surface.get_rect());
	surface.draw_direct(t_screen_point(0, 0), *m_back_buffer, m_back_buffer->get_rect());
}

VA(0x004f5480, 0x9d)
void t_adventure_map_window::on_size_change(t_screen_rect const& rect)
{
	bool is_changed = m_back_buffer == NULL;

	if (get_screen_rect().height() != rect.height() || get_screen_rect().width() != rect.width())
		is_changed = true;
	if (is_changed)
	{
		t_screen_point view_point = get_view_pos();

		t_map_renderer::move_view(view_point, t_screen_point(rect.width(), rect.height()));
		get_frame()->resize_view(rect);
	}
}

VA(0x004f5520, 0x1b1)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_adventure_map_window::create_back_buffer(t_screen_point const& size)
{
	m_back_buffer = new t_dib_section<unsigned short>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	return m_back_buffer;
}

VA(0x004f5bd0, 0x3d)
void t_adventure_map_window::on_rects_dirtied(std::vector<t_screen_rect> const& rects)
{
	for (int i = 0; i < rects.size(); i++)
		invalidate(rects[i]);
}

VA(0x004f5c10, 0x40)
void t_adventure_map_window::on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size)
{
	get_frame()->resize_view(t_screen_rect(pos, size));
}

void t_adventure_map_window::drag(t_screen_point point)
{
	t_screen_point delta = m_drag_point - point;

	t_screen_point view_point = get_view_pos() + delta;

	m_drag_point = point;
	move_view(view_point);
}

VA(0x004f5c50, 0x2d)
void t_adventure_map_window::left_button_down(t_mouse_event const& event)
{
	if (capture_mouse())
	{
		m_dragging = true;
		m_drag_point = event.screen_point;
	}
}

// Retail bug: the end of a drag counts as a click, too. The army gets a way to that cell, or a
// spell that waits for its target is cast there or put away.
//
// Retail bug: it does not ask whether the button was pressed here. The release after a double click
// in the overview of the kingdom gives the army that was just selected a new way.
VA(0x004f5c80, 0x3d3)
void t_adventure_map_window::left_button_up(t_mouse_event const& event)
{
	// Evidence: place and length of the assertion are those of the debug build, the words are ours.
	assert(m_frame != NULL);
	if (m_dragging)
	{
		drag(event.screen_point);
		release_mouse();
		m_dragging = false;
	}
	if (!m_frame->can_act())
		return;
	if (m_object_mover != NULL)
	{
		halt_movement();
		return;
	}
	if (m_spell_targeter != NULL)
	{
		m_spell_targeter->cast_spell(*this, event.point);
		clear_spell_targeter();
		return;
	}

	t_army* army = m_frame->get_selected_army();

	if (army == NULL)
		return;

	t_adventure_path_point point;
	t_adventure_path       path;

	if (!get_path_point(event.point, point))
		return;
	if (!show_move_path())
	{
		m_frame->get_path_finder()->get_path(point, path);
		army->set_path(path);
	}
	if (army->get_destination() == point)
	{
		m_frame->start_army_moving(army);
		return;
	}
	if (!m_frame->get_path_finder()->get_path(point, path))
	{
		army->set_path(path);
		return;
	}
	army->set_path(path);
	m_adventure_map->display_path(path, army->get_movement());
	m_frame->update_buttons();
}

VA(0x004f6060, 0x22c)
void t_adventure_map_window::left_double_click(t_mouse_event const& event)
{
	if (m_dragging)
		return;

	t_army*             army = m_frame->get_selected_army();
	t_adventure_object* object = get_object(event.point);

	if (army != NULL)
	{
		if (m_object_mover != NULL)
			return;
		if (army == object)
		{
			army->left_double_click(event, m_frame);
			return;
		}

		t_level_map_point_2d point;

		if (tile_hit_test(event.point, point))
		{
			point.level = get_view_level();
			if (!army->get_path().empty() && army->get_destination() == point)
			{
				// Evidence: place and length of the assertion are those of the debug build, the
				// words are ours; it asks the army for a number.
				assert(army->get_next_step_cost() > 0);
				if (army->get_movement() >= army->get_next_step_cost())
					return;
			}
		}
	}
	if (object != NULL && object->is_visible_to(get_team_view()))
		object->left_double_click(event, m_frame);
}

DATA_AT(0x00a99410)
static t_external_string const k_off_the_map("off_the_map.description");
DATA_AT(0x00a993f8)
static t_external_string const k_unexplored_text("unexplored.description");

VA(0x004f64b0, 0x2ad)
void t_adventure_map_window::right_button_up(t_mouse_event const& event)
{
	t_adventure_object* object = get_object(event.point);

	if (object != NULL && object->is_visible_to(get_team_view()))
	{
		object->right_click(event, m_frame);
		return;
	}

	std::string     text;
	t_adv_map_point point;

	point.level = get_view_level();
	point.on_bridge = false;
	if (!tile_hit_test(event.point, point))
		text = k_off_the_map;
	else
	{
		t_adventure_tile const& tile = m_adventure_map->get_adv_tile(point);

		if (tile.get_visibility(get_team_view()) == k_tile_unexplored)
			text = k_unexplored_text;
		else if (tile.get_road_type() != k_road_none)
			text = get_road_type_description(tile.get_road_type());
		else if (tile.get_rock_terrain_type() != k_rock_none)
			text = get_rock_terrain_type_description(tile.get_rock_terrain_type());
		else
			text = get_terrain_type_description(tile.get_terrain(), tile.get_terrain_subtype());
	}
	show_popup_text(text, event.screen_point);
}

VA(0x004f6780, 0x13c)
t_bitmap_cursor const& t_adventure_map_window::get_move_cursor(t_adventure_path_point const& point) const
{
	t_army*             army = m_frame->get_selected_army();
	t_adventure_object* object = m_adventure_map->get_trigger_object(point.previous, point.direction, army);

	if (object != NULL && !hidden_by_fog_of_war(*object))
		return object->get_cursor(*this, army);
	if (point.visible_enemy_near)
		return m_attack_cursor;
	if (use_boat_cursors() && get_map().is_land(point))
		return m_anchor_cursor;
	return get_move_cursor();
}

VA(0x004f68c0, 0x177)
t_mouse_window* t_adventure_map_window::get_new_cursor(t_screen_point point) const
{
	if (m_object_mover != NULL)
		return m_normal_cursor.window;
	if (m_spell_targeter != NULL)
	{
		if (m_spell_targeter->is_valid_target(*this, point))
			return m_spell_cursor;
		return m_normal_cursor.window;
	}

	t_army* army = m_frame->get_selected_army();

	if (army == NULL)
		return m_normal_cursor.window;

	int max_movement = army->get_max_movement();

	if (max_movement == 0)
		return m_normal_cursor.window;

	t_adventure_path_point path_point;

	if (!get_path_point(point, path_point))
		return m_normal_cursor.window;

	// How many days the army needs beyond today: a way of 50 with 20 left and 25 for each day takes
	// (50 + 25 - 20 - 1) / 25 = 2 more.
	int turns;

	if (path_point.move_cost > army->get_movement())
		turns = (path_point.move_cost + max_movement - army->get_movement() - 1) / max_movement;
	else
		turns = 0;

	t_bitmap_cursor const& cursor = get_move_cursor(path_point);

	// The first four layers of a cursor bear no number, a 2, a 3 and a 4+; the
	// last one is the hot spot.
	if (turns >= cursor.bitmap_window->get_frame_count() - 1)
		turns = cursor.bitmap_window->get_frame_count() - 2;
	if (turns < 0)
		turns = 0;
	cursor.bitmap_window->set_frame(turns);
	return cursor.window;
}

void t_adventure_map_window::update_cursor(t_screen_point point)
{
	t_mouse_window* cursor = get_new_cursor(point);

	if (cursor != get_cursor(false))
		set_cursor(cursor);
}

VA(0x004f6a40, 0x71)
void t_adventure_map_window::update_cursor()
{
	t_screen_point point = get_mouse_position(this);
	t_screen_rect  rect = get_client_rect();

	if (!is_point_in_rect(point, rect))
		return;
	update_cursor(point);
}

VA(0x004f6ac0, 0x108)
void t_adventure_map_window::mouse_move(t_mouse_event const& event)
{
	if (!m_dragging)
	{
		if (get_mouse_position(this) != event.point)
			return;
		update_cursor(event.point);
		return;
	}
	if (!event.left_button)
	{
		release_mouse();
		m_dragging = false;
		return;
	}
	if (get_mouse_position(this) != event.point)
		return;
	drag(event.screen_point);
}

// The cell of a bridge under the mouse. Of a bridge of two cells the second one lies to the lower
// right if they are in a row, else to the lower left, and its upper corner divides them.
VA(0x004f6bd0, 0x159)
bool t_adventure_map_window::get_bridge_point(t_screen_point const& point, t_adv_map_point& result) const
{
	int id = adv_object_hit_test(point);

	if (id == k_no_object)
		return false;

	t_adventure_object const& object = m_adventure_map->get_adv_object(id);
	t_adv_map_point           position = object.get_position();

	if (!object.is_bridge() && !position.on_bridge)
		return false;

	t_footprint const& footprint = object.get_footprint();
	t_map_point_2d     size = footprint.get_size();

	result = position;
	result.on_bridge = true;
	if (size.column > 1 || size.row > 1)
	{
		t_adv_map_point next;

		next = result;
		if (size.column > 1)
			next.column++;
		else
			next.row++;

		int x = m_adventure_map->get_screen_point(next).x;

		x -= get_view_pos().x;
		if (size.column > 1)
		{
			if (point.x >= x)
				result = next;
		}
		else
		{
			if (point.x < x)
				result = next;
		}
	}
	return true;
}

// The end of the way to this cell. Beside an enemy that the player sees the way goes on to the
// enemy.
VA(0x004f6d30, 0x3a7)
bool t_adventure_map_window::get_path_point(t_adv_map_point const& point, t_adventure_path_point& result) const
{
	t_army* army = m_frame->get_selected_army();

	if (army == NULL)
		return false;
	if (!m_adventure_map->is_valid(point))
		return false;
	if (m_adventure_map->is_blocked(point) && !m_adventure_map->is_trigger(point))
		return false;
	if (!army->is_boat() && !point.on_bridge && m_adventure_map->is_ocean(point) && !m_adventure_map->is_trigger(point))
		return false;

	t_adventure_path_finder*     path_finder = m_frame->get_path_finder();
	t_adventure_path_data const* data = &path_finder->get_data(point);
	t_adv_map_point              destination = point;

	if (data->visible_enemy_near && !m_adventure_map->is_trigger(point))
	{
		t_direction         direction = data->visible_enemy_direction;
		t_adventure_object* object = m_adventure_map->get_trigger_object(point, direction, army);
		t_army*             enemy = dynamic_cast<t_army*>(object);

		if (enemy != NULL)
		{
			destination += get_direction_offset(direction);
			data = &path_finder->get_data(destination);
		}
	}
	result = t_adventure_path_point(destination, *data);
	return result.is_reached && result.move_cost > 0;
}

// If the point meets no picture, the ground decides: an object whose place covers the tile counts
// too if an army can set it off.
VA(0x004f70e0, 0x165)
int t_adventure_map_window::adv_object_hit_test(t_screen_point const& point) const
{
	int result = t_map_renderer::adv_object_hit_test(point);

	if (result != k_no_object)
		return result;

	t_adv_map_point map_point;

	map_point.level = get_view_level();
	map_point.on_bridge = false;
	if (!tile_hit_test(point, map_point))
		return k_no_object;

	t_adventure_tile const& tile = m_adventure_map->get_adv_tile(map_point);

	if (tile.get_visibility(get_team_view()) == k_tile_unexplored)
		return k_no_object;

	int             count = tile.get_intersecting_object_count();
	t_adv_map_point trigger_cell;

	for (int i = 0; i < count; i++)
	{
		int                       id = tile.get_intersecting_object_id(i);
		t_adventure_object const& object = m_adventure_map->get_adv_object(id);

		if (object.get_trigger_cell(trigger_cell) && !object.get_position().on_bridge)
			return id;
	}
	return k_no_object;
}

// If the army cannot come to the cell under the mouse, but the point meets the picture of an
// object, the way leads to the nearest cell of the object that the army can set off.
VA(0x004f7300, 0x30e)
bool t_adventure_map_window::get_path_point(t_screen_point const& point, t_adventure_path_point& result) const
{
	t_army* army = m_frame->get_selected_army();

	if (army == NULL)
		return false;

	t_adv_map_point map_point;

	map_point.level = get_view_level();
	map_point.on_bridge = false;
	if ((!army->is_boat() && get_bridge_point(point, map_point)) || tile_hit_test(point, map_point))
	{
		if (get_path_point(map_point, result))
			return true;
	}

	int id = adv_object_hit_test(point);

	if (id == k_no_object)
		return false;

	t_adventure_object& object = m_adventure_map->get_adv_object(id);
	t_map_point_2d      start = object.get_position();
	t_map_point_2d      end = start + object.get_footprint().get_size();

	if (start.row < 0)
		start.row = 0;
	if (start.column < 0)
		start.column = 0;

	int size = m_adventure_map->get_size();

	if (end.row > size)
		end.row = size;
	if (end.column > size)
		end.column = size;

	bool is_found = false;

	map_point.on_bridge = false;
	for (map_point.row = start.row; map_point.row < end.row; map_point.row++)
	{
		int first = m_adventure_map->get_row_start(map_point.row);

		if (first < start.column)
			first = start.column;

		int last = m_adventure_map->get_row_end(map_point.row);

		if (last > end.column)
			last = end.column;
		for (map_point.column = first; map_point.column < last; map_point.column++)
		{
			if (m_adventure_map->get_trigger_object(map_point, army) != &object)
				continue;

			t_adventure_path_point path_point;

			if (get_path_point(map_point, path_point) && (!is_found || path_point.move_cost < result.move_cost))
			{
				result = path_point;
				is_found = true;
			}
		}
	}
	return is_found;
}

VA(0x004f7610, 0xe6)
t_adventure_object* t_adventure_map_window::get_object(t_screen_point point) const
{
	t_adventure_path_point path_point;

	if (get_path_point(point, path_point))
	{
		t_adventure_object* object = m_adventure_map->get_trigger_object(path_point.previous, path_point.direction,
		                                                       m_frame->get_selected_army());

		if (object != NULL && !hidden_by_fog_of_war(*object))
			return object;
	}

	int id = adv_object_hit_test(point);

	if (id == k_no_object)
		return NULL;
	return &m_adventure_map->get_adv_object(id);
}

VA(0x004f7700, 0xb1)
bool t_adventure_map_window::is_visible(t_screen_point const& point) const
{
	t_screen_point size = get_view_size();
	t_screen_point view_point = get_view_pos();
	t_screen_rect  rect(view_point, size);

	rect.left += k_view_margin;
	rect.top += k_view_margin;
	rect.right -= k_view_margin;
	rect.bottom -= k_view_margin;
	if (rect.height() < k_minimum_view_size)
	{
		int middle = (rect.bottom + rect.top) / 2;

		rect.top = middle - k_minimum_view_size / 2;
		rect.bottom = middle + k_minimum_view_size / 2;
	}
	if (rect.width() < k_minimum_view_size)
	{
		int middle = (rect.left + rect.right) / 2;

		rect.left = middle - k_minimum_view_size / 2;
		rect.right = middle + k_minimum_view_size / 2;
	}
	return is_point_in_rect(point, rect);
}

VA(0x004f77c0, 0x7d)
bool t_adventure_map_window::is_visible(t_level_map_point_2d const& point) const
{
	t_screen_point screen_point = m_adventure_map->get_screen_point(point);

	screen_point.y -= m_adventure_map->get_tile_vertex(point).get_height();
	return is_visible(screen_point);
}

// The text for the place under the cursor. The balloon help of an object that the team can see
// comes first, also on unexplored ground. Otherwise unexplored ground says only that, and
// explored ground names its road, or without one its rock terrain, or without that its terrain.
// The coordinates stand in front if the option for them is on, and a bridge is hit before the
// ground unless the selected army is a boat.
VA(0x004f7840, 0x667)
std::string t_adventure_map_window::get_help_text(t_screen_point point) const
{
	DATA_AT(0x00a993e0)
	static t_external_string const k_coordinates("adventure_coordinates.misc");
	DATA_AT(0x00a993c8)
	static t_external_string const k_unexplored("unexplored.misc");
	std::string                    result;
	std::string                    coordinates;
	bool                           show_coordinates = show_adventure_coordinates();
	t_adv_map_point                map_point;
	bool                           is_explored = false;
	bool                           is_on_map = false;
	int                            team = get_team_view();
	t_army*                        army = m_frame->get_selected_army();

	map_point.level = get_view_level();
	map_point.on_bridge = false;
	if (army == NULL || !army->is_boat())
		is_on_map = get_bridge_point(point, map_point);
	if (!is_on_map)
		is_on_map = tile_hit_test(point, map_point);
	if (is_on_map)
	{
		if (team >= 0)
		{
			t_abstract_adventure_tile const& tile = m_adventure_map->get_tile(map_point);

			if (tile.get_visibility(team) != k_tile_unexplored)
				is_explored = true;
		}
		else
			is_explored = true;
	}
	coordinates = format_string(k_coordinates, map_point.row, map_point.column);

	t_adventure_object* object = get_object(point);

	if (object != NULL && object->is_visible_to(team))
	{
		std::string const& help_text = object->get_balloon_help();

		if (!help_text.empty())
		{
			if (show_coordinates)
				result = coordinates;
			result += help_text;
			return result;
		}
	}
	if (!is_explored)
		result = k_unexplored;
	else
	{
		if (show_coordinates)
			result = coordinates;

		t_adventure_tile const& tile = m_adventure_map->get_adv_tile(map_point);

		if (tile.get_road_type() != k_road_none)
			result += get_road_type_name(tile.get_road_type());
		else if (tile.get_rock_terrain_type() != k_rock_none)
			result += get_rock_terrain_type_name(tile.get_rock_terrain_type());
		else
			result += get_terrain_type_name(tile.get_terrain(), tile.get_terrain_subtype());
	}
	return result;
}

VA(0x004f7ed0, 0x74)
void t_adventure_map_window::on_close()
{
	if (m_adventure_map != NULL)
		m_adventure_map->attach(NULL);
	m_object_mover = NULL;
	m_adventure_map = NULL;
	enable_animation(false);
}

VA(0x004f7f50, 0xcc)
bool t_adventure_map_window::halt_movement()
{
	if (m_attacking_army != NULL)
		return false;
	if (m_object_mover != NULL)
	{
		t_counted_ptr<t_army_mover> mover = m_object_mover;

		m_object_mover = NULL;
		get_frame()->refresh_path();
		mover->cancel_move();
	}
	m_frame->update_buttons();
	return true;
}

VA(0x004f8020, 0x1bd)
void t_adventure_map_window::run_object_mover(t_counted_ptr<t_army_mover> mover, bool can_cancel)
{
	t_counted_ptr<t_window>        window = this; // both live until the army has arrived
	t_counted_ptr<t_adventure_map> map = m_adventure_map;

	clear_spell_targeter();
	m_object_mover = mover;
	m_frame->reset_pathfinder();

	t_override_input input;

	if (can_cancel)
	{
		t_handler handler = bound_handler(*mover, &t_army_mover::cancel_move);

		input.set_input_handler(handler);
	}
	mover->on_idle();
	while (!map->is_game_over() && !mover->is_done())
		process_message();
}

// An enemy that has the army in its reach comes and attacks it; the handler is called before. The
// hidden army of another player stays where it is.
VA(0x004f81e0, 0x52b)
void t_adventure_map_window::check_enemy_attack(t_army* army, t_handler handler)
{
	if (m_attacking_army != NULL)
		return;
	if (army->empty() || army->is_graveyard())
		return;

	t_owned_ptr<t_adventure_path_finder> new_path_finder;
	t_adv_map_point                      position;

	position = army->get_position();

	t_adventure_path_finder* frame_path_finder = m_frame->get_path_finder();
	t_adventure_path_finder* path_finder;

	if (frame_path_finder->get_army() == army)
		path_finder = frame_path_finder;
	else
	{
		new_path_finder.reset(new t_adventure_path_finder(*m_adventure_map));
		path_finder = new_path_finder.get();
		path_finder->set_army(army);
	}
	if (!path_finder->get_data(position).enemy_near)
		return;

	t_direction direction;
	t_army*     enemy = find_enemy(*m_adventure_map, *path_finder, position, *army, &direction);

	assert(enemy != NULL);
	if (enemy == NULL)
		return;

	t_level_map_point_2d enemy_position = enemy->get_position(); // Dead in retail (never read)

	// In the debug build the enemy could retreat here:
	//     if ((abs(enemy_position.row - position.row) > 1
	//          || abs(enemy_position.column - position.column) > 1)
	//         && enemy->ai_value() * 5.0 <= army->ai_value()
	//         && attempt_retreat(enemy, direction, this))
	//         return;
	//
	// Evidence: with these lines all calls and the size equal those of the debug build. The Mac
	// version of 2.2 still has them; of the game only the first call is left.
	if (enemy->get_owner_number() >= 0)
	{
		int team;

		if (army->get_owner_number() < 0)
			team = k_no_team;
		else
			team = army->get_owner()->get_team();
		if (!enemy->is_visible_to(team))
			return;
	}

	t_adventure_path path;

	new_path_finder.reset(new t_adventure_path_finder(*m_adventure_map));
	path_finder = new_path_finder.get();
	path_finder->set_army(enemy);
	path_finder->set_path_type(k_path_search_enemy_attack);
	if (!path_finder->get_path(army->get_position(), path))
		return;
	handler();

	t_counted_ptr<t_army_mover>           mover; // Dead in retail (never used): the debug build has it
	t_counted_ptr<t_adventure_map_window> window = this;

	m_attacking_army = enemy;
	enemy->set_path(path);
	m_adventure_map->clear_path();
	m_adventure_map->clear_selection();
	enemy->set_in_combat(true);
	run_object_mover(new t_enemy_army_attack(this, enemy, army), false);
}

// Dead in retail (never called): the enemy that check_enemy_attack has found could step back before
// it attacks, see there. False if the next cell in the direction is not free; otherwise the army
// goes there.
//
// Evidence: size and all calls are those of the debug build. Version 1.1 has the whole function,
// copied into check_enemy_attack (0x004e6a80).
static bool attempt_retreat(t_army* army, t_direction direction, t_adventure_map_window* window)
{
	t_adventure_map& map = *army->get_map();
	t_adv_map_point  position = army->get_position();

	position += get_direction_offset(direction);
	if (!map.is_valid(position))
		return false;

	t_adventure_tile& tile = map.get_adv_tile(position);

	if (tile.blocks_army(*army, map, true, k_path_search_open))
		return false;
	window->move_enemy_army(army, position);
	return true;
}

VA(0x004f8710, 0x28)
void t_adventure_map_window::clear_enemy_attack()
{
	m_attacking_army = NULL;
}

VA(0x004f8740, 0x2ac)
void t_adventure_map_window::move_enemy_army(t_army* army, t_adv_map_point const& point)
{
	t_adventure_path        path;
	t_adventure_path_finder path_finder(*m_adventure_map);

	path_finder.set_army(army);
	path_finder.set_path_type(k_path_search_enemy_attack);
	if (!path_finder.get_path(point, path))
		return;
	m_attacking_army = army;
	army->set_path(path);
	m_adventure_map->clear_path();
	m_adventure_map->clear_selection();
	run_object_mover(new t_enemy_army_mover(this, army), false);
}

// Dead in retail (never called).
t_army* t_adventure_map_window::get_attacking_army() const
{
	return m_attacking_army;
}

bool t_adventure_map_window::hidden_by_fog_of_war(t_adventure_object const& object) const
{
	return object.hidden_by_fog_of_war(get_team_view());
}

VA(0x004f89f0, 0x9e)
void t_adventure_map_window::clear_spell_targeter()
{
	if (m_spell_targeter.get() != NULL)
	{
		m_spell_targeter = NULL;
		update_cursor();
	}
}

VA(0x004f8a90, 0xe4)
void t_adventure_map_window::set_spell_targeter(t_counted_ptr<t_adventure_spell_targeter> targeter)
{
	// Evidence: the second assertion of the debug build is about a counted pointer among the
	// members; that it is the map is ours, m_spell_cursor would fit too.
	assert(targeter.get());
	assert(m_adventure_map);
	m_spell_targeter = targeter;
	update_cursor();
}

VA(0x004f8b80, 0x23)
bool t_adventure_map_window::use_boat_cursors() const
{
	t_army* army = m_frame->get_selected_army();

	if (army == NULL)
		return false;
	return army->is_boat();
}
