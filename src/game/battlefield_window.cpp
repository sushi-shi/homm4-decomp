#include "precompiled.h"

#include "battlefield_window.h"

#include <assert.h>
#include <memory>

#include "adventure_map.h"
#include "battlefield_terrain_map.h"
#include "bitmap_layer.h"
#include "combat_area_shader_map.h"
#include "combat_context.h"
#include "combat_grid_colors.h"
#include "combat_window.h"
#include "convert_16_bit.h"
#include "draw_terrain.h"
#include "game_time.h"
#include "main_window.h"
#include "mouse_event.h"
#include "mouse_window.h"
#include "shared_ptr.h"
#include "va.h"

namespace
{
	// A square of the window has this many pixels in each direction, as a power of 2.
	int const k_view_cell_shift = 5;
	int const k_view_cell_size = 1 << k_view_cell_shift;

	int greatest_common_divisor(int left, int right)
	{
		while (right != 0)
		{
			int remainder = left % right;

			left = right;
			right = remainder;
		}
		return left;
	}

	// Makes a picture smaller or larger. Each pixel gets the mean color of the area that
	// it covers in the source.
	//
	// Both pictures are laid over each other on a grid fine enough for the edges of the pixels of
	// both. For 3 pixels made of 4 it has 12 steps:
	//
	//   source  |  .  .  |  .  .  |  .  .  |  .  .  |
	//   result  |  .  .  .  |  .  .  .  |  .  .  .  |
	//
	class t_bitmap16_scaler
	{
	public:
		t_bitmap16_scaler(t_abstract_bitmap<unsigned short> const& source, t_screen_point const& size);

		std::auto_ptr<t_abstract_bitmap<unsigned short> > operator()();

	private:
		struct t_work_pixel
		{
			t_work_pixel()
				: red(0), green(0), blue(0)
			{
			}

			unsigned long red;
			unsigned long green;
			unsigned long blue;
		};

		void accumulate_src_row(unsigned short const* src, int height);
		void fill_dest_row(unsigned short* dest);

		t_abstract_bitmap<unsigned short> const& m_source;
		t_screen_point const&                    m_dest_size;
		t_screen_point                           m_source_size;
		t_screen_point                           m_divisor;
		t_screen_point                           m_source_step; // the size of a pixel of the source on the grid
		t_screen_point                           m_dest_step;
		int                                      m_dest_area;
		t_screen_point                           m_grid_size;
		std::vector<t_work_pixel>                m_work_row; // the sums for a row of the result
	};

	VA(0x00587180, 0x105)
	t_bitmap16_scaler::t_bitmap16_scaler(t_abstract_bitmap<unsigned short> const& source, t_screen_point const& size)
		: m_source(source), m_dest_size(size), m_source_size(m_source.get_width(), m_source.get_height()),
		  m_divisor(greatest_common_divisor(m_source_size.x, m_dest_size.x),
	                greatest_common_divisor(m_source_size.y, m_dest_size.y)),
		  m_source_step(m_dest_size.x / m_divisor.x, m_dest_size.y / m_divisor.y),
		  m_dest_step(m_source_size.x / m_divisor.x, m_source_size.y / m_divisor.y),
		  m_dest_area(m_dest_step.x * m_dest_step.y),
		  m_grid_size(m_source_step.x * m_source_size.x, m_source_step.y * m_source_size.y), m_work_row(m_dest_size.x)
	{
		assert(m_dest_size.x > 0 && m_dest_size.y > 0);
		assert(m_source_size.x > 0 && m_source_size.y > 0);
		assert(m_grid_size.x == m_dest_step.x * m_dest_size.x);
		assert(m_grid_size.y == m_dest_step.y * m_dest_size.y);
	}

	VA(0x00587290, 0x253)
	std::auto_ptr<t_abstract_bitmap<unsigned short> > t_bitmap16_scaler::operator()()
	{
		std::auto_ptr<t_abstract_bitmap<unsigned short> > result(new t_memory_bitmap<unsigned short>(m_dest_size.x, m_dest_size.y));
		unsigned short*                                   dest = result->get_data_ptr();
		int                                               y = 0;
		int                                               dest_y = 0;
		unsigned short const*                             source;
		int                                               next_y;
		int                                               height;

		for (source = m_source.get_data_ptr(); y < m_grid_size.y; y = next_y, source = m_source.advance_line(source))
		{
			next_y = y + m_source_step.y;
			while (next_y > dest_y + m_dest_step.y)
			{
				dest_y += m_dest_step.y;
				height = dest_y - y;
				y = dest_y;
				accumulate_src_row(source, height);
				fill_dest_row(dest);
				dest = result->advance_line(dest);
			}
			height = next_y - y;
			accumulate_src_row(source, height);
		}
		fill_dest_row(dest);
		return result;
	}

	VA(0x005874f0, 0x128)
	void t_bitmap16_scaler::accumulate_src_row(unsigned short const* src, int height)
	{
		int           dest_x = 0;
		t_work_pixel* work_pixel = m_work_row.begin();
		int           x = 0;
		int           next_x;
		int           width;

		for (unsigned short const* pixel = src; x < m_grid_size.x; x = next_x, pixel++)
		{
			next_x = x + m_source_step.x;

			int red = red_channel(*pixel) * height;
			int green = green_channel(*pixel) * height;
			int blue = blue_channel(*pixel) * height;

			while (next_x > dest_x + m_dest_step.x)
			{
				t_work_pixel& sum = *work_pixel;

				dest_x += m_dest_step.x;
				width = dest_x - x;
				x = dest_x;
				sum.red += red * width;
				sum.green += green * width;
				sum.blue += blue * width;
				work_pixel++;
			}

			t_work_pixel& sum = *work_pixel;

			width = next_x - x;
			sum.red += red * width;
			sum.green += green * width;
			sum.blue += blue * width;
		}
	}

	void t_bitmap16_scaler::fill_dest_row(unsigned short* dest)
	{
		unsigned short* pixel = dest;
		t_work_pixel*   work_pixel;

		for (work_pixel = m_work_row.begin(); work_pixel != m_work_row.end(); work_pixel++)
		{
			t_work_pixel& sum = *work_pixel;
			unsigned char red = sum.red / m_dest_area;
			unsigned char green = sum.green / m_dest_area;
			unsigned char blue = sum.blue / m_dest_area;

			*pixel = convert_to_16_bit(t_pixel_24(red, green, blue));
			pixel++;
			sum.red = 0;
			sum.green = 0;
			sum.blue = 0;
		}
	}

	inline std::auto_ptr<t_abstract_bitmap<unsigned short> > scale_bitmap16(t_abstract_bitmap<unsigned short> const& source,
	                                                                        t_screen_point const&                    size)
	{
		t_bitmap16_scaler scaler(source, size);

		return scaler();
	}
}

void t_battle_view_cells::set_size(t_screen_point const& size)
{
	m_size = size;
	resize(size.x * size.y);
}

VA(0x00587620, 0x4fa)
t_battlefield_window::t_battlefield_window(t_screen_point const& position, t_window* parent, t_counted_ptr<t_battlefield> battlefield,
                                           t_battlefield_terrain_map const&                                     terrain_map,
                                           std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps,
                                           bool                                                                 draw_ground)
	: t_window(t_screen_rect(position, battlefield->get_view_size()), k_opaque, parent)
{
	t_screen_point size = battlefield->get_view_size();
	t_screen_point terrain_size = t_battlefield_terrain_map::get_view_size();
	t_screen_rect  rect(0, 0, terrain_size.x, terrain_size.y);

	m_time = get_time();
	m_battlefield = battlefield;
	rect -= t_screen_point(0, battlefield->get_base_height());
	if (size == terrain_size)
	{
		m_background.reset(new t_memory_bitmap<unsigned short>(size.x, size.y));
		if (draw_ground)
			draw_terrain<t_battlefield_terrain_map const&>(terrain_map, 0, rect, *m_background, t_screen_point(0, 0), false);
		if (!preset_maps.empty())
			draw_preset_background_onto(preset_maps, m_background.get());
	}
	else
	{
		t_memory_bitmap<unsigned short> bitmap(terrain_size.x, terrain_size.y);

		if (draw_ground)
			draw_terrain<t_battlefield_terrain_map const&>(terrain_map, 0, rect, bitmap, t_screen_point(0, 0), false);
		if (!preset_maps.empty())
			draw_preset_background_onto(preset_maps, &bitmap);
		m_background = scale_bitmap16(bitmap, size);
	}

	t_screen_point cells_size;

	cells_size.x = (get_width() + k_view_cell_size - 1) >> k_view_cell_shift;
	cells_size.y = (get_height() + k_view_cell_size - 1) >> k_view_cell_shift;
	m_shadow_cells.set_size(cells_size);
	m_cells.set_size(cells_size);
	battlefield->add_viewer(this);
	m_area_shader = new t_combat_area_shader(battlefield);
	battlefield->place_object(m_area_shader.get(), t_map_point_3d(0, 0, 0));

	t_combat_object_list::iterator object = m_battlefield->objects_begin();
	t_combat_object_list::iterator end = m_battlefield->objects_end();

	for (; object != end; object++)
		invalidate_object(**object);
}

VA(0x00587d00, 0x13b)
t_battlefield_window::~t_battlefield_window()
{
	m_battlefield->remove_viewer(this);
}

static void remove_underlays(t_battlefield& battlefield, t_abstract_bitmap<unsigned short>& bitmap);

VA(0x00587e40, 0x17)
void t_battlefield_window::remove_underlays()
{
	::remove_underlays(*m_battlefield, *m_background);
}

// Retail bug: only the first part of an object is drawn into the picture of the ground, and
// remove_object takes all parts away. t_compound_object_model divides an object whose footprint is
// no square into parts of one cell or a few. So of most cracks and of many bushes on the ground
// only the corner at the back shows, and the rest of a crack is an obstacle that nobody sees.
VA(0x00587e60, 0xcf)
static void remove_underlays(t_battlefield& battlefield, t_abstract_bitmap<unsigned short>& bitmap)
{
	t_combat_object_list::iterator position = battlefield.objects_begin();
	t_combat_object_list::iterator end = battlefield.objects_end();
	t_screen_point                 point;

	while (position != end)
	{
		t_abstract_combat_object* object = *position;

		++position;
		if (!object->is_underlay() || object->is_animated())
			continue;

		// The parts of an object stand one behind the other and go together.
		t_compound_object* compound_object = object->get_compound_object();

		if (compound_object != 0)
		{
			while (position != end && (*position)->get_compound_object() == compound_object)
				++position;
		}
		point = object->get_shadow_screen_point();
		object->draw_shadow_to(0, bitmap, point);
		point = object->get_screen_position();
		object->draw_to(0, bitmap, point);
		battlefield.remove_object(object);
	}
}

void t_battlefield_window::draw_preset_background_onto(
	std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, t_abstract_bitmap<unsigned short>* bitmap)
{
	for (int i = 0; i < preset_maps.size(); i++)
	{
		t_bitmap_layer& backdrop = preset_maps[i]->get_backdrop();

		backdrop.draw_to(*bitmap, t_screen_point(0, 0));
	}
}

// The squares that a part of the window touches.
static void compute_view_rect(t_screen_rect const& rect, t_screen_rect& view_rect, t_screen_point const& size);
static void update_view_rect(t_battlefield& battlefield, t_screen_rect const& new_rect, t_counted_ptr<t_abstract_combat_object> object,
                             t_screen_rect const& old_rect, t_battle_view_cells& cells);

VA(0x00587f30, 0x24f)
void t_battlefield_window::invalidate_object(t_abstract_combat_object& object)
{
	t_screen_rect  rect;
	t_screen_rect  view_rect;
	t_screen_point point;

	point = object.get_shadow_screen_point();
	rect = object.get_shadow_rect(0) + point;
	invalidate(rect);
	if (object.get_alpha() == 0 || object.get_list_position() == 0)
		view_rect = t_screen_rect(0, 0, 0, 0);
	else
		compute_view_rect(rect, view_rect, m_cells.get_size());
	update_view_rect(*m_battlefield, view_rect, &object, object.get_shadow_view_rect(), m_shadow_cells);
	object.set_shadow_view_rect(view_rect);
	point = object.get_screen_position();
	rect = object.get_rect(0) + point;
	invalidate(rect);
	if (object.get_alpha() == 0 || object.get_list_position() == 0)
		view_rect = t_screen_rect(0, 0, 0, 0);
	else
		compute_view_rect(rect, view_rect, m_cells.get_size());
	update_view_rect(*m_battlefield, view_rect, &object, object.get_view_rect(), m_cells);
	object.set_view_rect(view_rect);
}

VA(0x005881a0, 0x6a)
static void compute_view_rect(t_screen_rect const& rect, t_screen_rect& view_rect, t_screen_point const& size)
{
	view_rect.left = rect.left >> k_view_cell_shift;
	view_rect.top = rect.top >> k_view_cell_shift;
	view_rect.right = (rect.right + k_view_cell_size - 1) >> k_view_cell_shift;
	view_rect.bottom = (rect.bottom + k_view_cell_size - 1) >> k_view_cell_shift;
	if (view_rect.left < 0)
		view_rect.left = 0;
	if (view_rect.top < 0)
		view_rect.top = 0;
	if (view_rect.right > size.x)
		view_rect.right = size.x;
	if (view_rect.bottom > size.y)
		view_rect.bottom = size.y;
}

static void insert_in_draw_order(t_battlefield& battlefield, t_abstract_combat_object* object, t_combat_object_list& list);

VA(0x00588210, 0x15e)
static void update_view_rect(t_battlefield& battlefield, t_screen_rect const& new_rect, t_counted_ptr<t_abstract_combat_object> object,
                             t_screen_rect const& old_rect, t_battle_view_cells& cells)
{
	if (new_rect != old_rect)
	{
		t_screen_point point;

		for (point.y = old_rect.top; point.y < old_rect.bottom; point.y++)
		{
			for (point.x = old_rect.left; point.x < old_rect.right; point.x++)
				cells.get(point).remove(object);
		}
		for (point.y = new_rect.top; point.y < new_rect.bottom; point.y++)
		{
			for (point.x = new_rect.left; point.x < new_rect.right; point.x++)
				insert_in_draw_order(battlefield, object, cells.get(point));
		}
	}
}

// The greatest depth comes first. Objects of the same depth keep the order of the battlefield.
VA(0x00588370, 0x148)
static void insert_in_draw_order(t_battlefield& battlefield, t_abstract_combat_object* object, t_combat_object_list& list)
{
	if (object->get_list_position() == 0)
		return;

	t_combat_object_list::iterator position;
	t_combat_object_list::iterator end = list.end();
	t_combat_object_list::iterator object_position;
	t_combat_object_list::iterator other_position;
	t_combat_object_list::iterator objects_end;
	int                            depth = object->get_depth();

	for (position = list.begin(); position != end; position++)
	{
		t_abstract_combat_object* other = *position;
		int                       other_depth = other->get_depth();

		if (other_depth < depth)
			break;
		if (other_depth > depth)
			continue;
		object_position = object->get_list_position();
		other_position = other->get_list_position();
		if (other_position == 0)
			continue;
		objects_end = battlefield.objects_end();
		object_position++;
		while (object_position != other_position && object_position != objects_end)
		{
			other_depth = (*object_position)->get_depth();
			if (other_depth < depth)
				break;
			object_position++;
		}
		if (object_position == other_position)
			break;
	}
	list.insert(position, object);
}

VA(0x005884c0, 0x21)
std::string t_battlefield_window::get_help_text(t_screen_point point) const
{
	return m_battlefield->get_help_text();
}

static void create_draw_list(t_battlefield& battlefield, t_screen_rect const& view_rect, t_battle_view_cells const& cells,
                             t_combat_object_list& list);

VA(0x00588620, 0x322)
void t_battlefield_window::paint(t_paint_surface& surface)
{
	surface.draw(*m_background);

	t_screen_rect                                    rect = surface.get_rect();
	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	t_combat_object_list                             shadow_list;
	t_combat_object_list                             list;
	t_screen_rect                                    view_rect;
	t_combat_object_list::const_iterator             position;
	t_combat_object_list::const_iterator             end;
	t_screen_point                                   point;
	t_abstract_combat_object*                        object;

	compute_view_rect(rect, view_rect, m_cells.get_size());
	create_draw_list(*m_battlefield, view_rect, m_shadow_cells, shadow_list);
	position = shadow_list.begin();
	end = shadow_list.end();
	for (; position != end; position++)
	{
		object = *position;

		// The shadow of what stands above the ground is drawn with it, over the objects below.
		if (object->is_elevated())
			insert_in_draw_order(*m_battlefield, object, list);
		else
		{
			point = object->get_shadow_screen_point();
			object->draw_shadow_to(m_time, *bitmap, point - rect.top_left());
			object->set_on_draw_list(false);
		}
	}
	create_draw_list(*m_battlefield, view_rect, m_cells, list);
	position = list.begin();
	end = list.end();
	for (; position != end; position++)
	{
		object = *position;

		if (object->is_elevated())
		{
			point = object->get_shadow_screen_point();
			object->draw_shadow_to(m_time, *bitmap, point - rect.top_left());
		}
		point = object->get_screen_position();
		object->draw_to(m_time, *bitmap, point - rect.top_left());
		object->set_on_draw_list(false);
	}
	list.clear();
}

VA(0x00588950, 0x97)
static void create_draw_list(t_battlefield& battlefield, t_screen_rect const& view_rect, t_battle_view_cells const& cells,
                             t_combat_object_list& list)
{
	t_screen_point                               point;
	t_combat_object_list::const_reverse_iterator position;
	t_combat_object_list::const_reverse_iterator end;

	for (point.y = view_rect.top; point.y < view_rect.bottom; point.y++)
	{
		for (point.x = view_rect.left; point.x < view_rect.right; point.x++)
		{
			t_combat_object_list const& cell = cells.get(point);

			position = cell.rbegin();
			end = cell.rend();
			for (; position != end; position++)
			{
				t_abstract_combat_object* object = *position;

				if (!object->is_on_draw_list() && object->get_list_position() != 0)
				{
					insert_in_draw_order(battlefield, object, list);
					object->set_on_draw_list(true);
				}
			}
		}
	}
}

VA(0x005889f0, 0x13)
void t_battlefield_window::left_button_down(t_mouse_event const& event)
{
	m_battlefield->left_button_down(event.point);
}

VA(0x00588a10, 0x13)
void t_battlefield_window::left_button_up(t_mouse_event const& event)
{
	m_battlefield->left_click(event.point);
}

VA(0x00588a30, 0x13)
void t_battlefield_window::right_button_up(t_mouse_event const& event)
{
	m_battlefield->right_click(event.point);
}

VA(0x00588a50, 0x5e)
void t_battlefield_window::mouse_move(t_mouse_event const& event)
{
	if (get_mouse_position(this) != event.point)
		return;
	update_cursor(event.point);
}

VA(0x00588ab0, 0x75)
void t_battlefield_window::update_cursor()
{
	t_screen_point point = get_mouse_position(this);

	t_screen_rect  rect = get_client_rect();

	if (!is_point_in_rect(point, rect))
		return;
	update_cursor(point);
}

void t_battlefield_window::update_cursor(t_screen_point point)
{
	t_mouse_window* cursor = m_battlefield->get_new_cursor(point);

	if (cursor != get_cursor(false))
		set_cursor(cursor);
}

VA(0x00588b30, 0x2b)
t_combat_object_list& t_battlefield_window::get_objects(t_screen_point const& point)
{
	return m_cells.get(point >> k_view_cell_shift);
}

VA(0x00588b60, 0x2df)
void t_battlefield_window::show_combat_grid(bool show)
{
	if (show)
	{
		if (m_battlefield == 0)
			return;
		if (m_battlefield->get_combat_window() == 0)
			return;

		t_counted_ptr<t_combat_context> context = m_battlefield->get_combat_window()->get_context();

		if (context == 0)
			return;

		t_adv_map_point const&  location = context->get_location();
		t_adventure_map*        adventure_map = context->get_adventure_map();
		t_adventure_tile const& tile = adventure_map->get_adv_tile(location);
		t_terrain_type          terrain = tile.get_terrain();

		if (m_battlefield->is_sea_battle())
			terrain = k_terrain_water;

		t_combat_grid_colors const& colors = get_combat_grid_colors(terrain, location.on_bridge);
		int                         size = m_battlefield->get_size();
		t_combat_area_shader_map    map(size);
		unsigned char               color_numbers[2];

		for (unsigned int i = 0; i < 2; i++)
		{
			if (colors.colors[i].is_transparent)
				color_numbers[i] = 0;
			else
				color_numbers[i] = map.add_color(colors.colors[i].color);
		}

		t_map_point_2d point(0, 0);

		for (point.row = 0; point.row < size; point.row++)
		{
			for (point.column = 0; point.column < size; point.column++)
			{
				if (!m_battlefield->is_valid(point))
					continue;

				t_battlefield_cell const& cell = m_battlefield->get_cell(point);

				if (cell.has_no_grid())
					continue;

				int index = (point.row + point.column) & 1;

				map.set(point, color_numbers[index]);
			}
		}
		m_area_shader->set_alpha(*m_battlefield, colors.alpha);
		m_area_shader->set_area(map, *m_battlefield);
	}
	else
		m_area_shader->clear(*m_battlefield);
}
