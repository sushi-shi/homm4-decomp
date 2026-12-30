#include "precompiled.h"

#include "quicksand.h"

#include <algorithm>
#include <stdlib.h>

#include "battlefield.h"
#include "battlefield_window.h"
#include "bitmap_cursor.h"
#include "bitmap_group_cache.h"
#include "can_cast.h"
#include "combat_actor_model_cache.h"
#include "combat_area_shader.h"
#include "combat_area_shader_map.h"
#include "combat_footprint.h"
#include "combat_reader.h"
#include "combat_spell.h"
#include "combat_spell_registration.h"
#include "combat_target.h"
#include "convert_16_bit.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "external_string.h"
#include "map_point_2d_list.h"
#include "options.h"

VA(0x007f1670, 0x11a)
static t_cached_ptr<t_combat_actor_model> get_quicksand_model(double scale)
{
	static t_combat_actor_model_cache_set models("spells.quicksand");

	return models.get(scale);
}

VA(0x007f1620, 0x4d)
t_quicksand::t_quicksand(t_battlefield& battlefield)
	: t_combat_actor(&battlefield, get_quicksand_model(battlefield.get_model_scale()), k_combat_actor_action_cast_spell,
	                 k_direction_northeast),
	  m_battlefield(battlefield)
{
}

bool t_quicksand::is_quicksand() const
{
	return true;
}

bool t_quicksand::is_underlay() const
{
	return true;
}

t_combat_object_type t_quicksand::get_object_type() const
{
	return k_combat_object_quicksand;
}

VA(0x007f17d0, 0x143)
bool t_quicksand::read(t_combat_reader& reader)
{
	t_battlefield& battlefield = reader.get_battlefield();

	if (!t_combat_actor::read(reader))
		return false;
	m_model = get_quicksand_model(battlefield.get_model_scale());
	return true;
}

VA(0x007f1920, 0xab)
void t_quicksand::on_placed()
{
	t_combat_footprint const& footprint = get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            position = get_cell_position();
	t_map_point_2d            offset;
	t_map_point_2d            cell;
	bool const*               is_covered = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		offset.column = 0;
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*is_covered++)
				continue;
			cell = position + offset;
			m_battlefield.get_cell(cell).set_quicksand(true);
		}
	}
}

void t_quicksand::on_removed()
{
}

namespace
{
// Shows how the ground softens.
class t_quicksand_creator : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_quicksand_creator(t_battlefield& battlefield, t_quicksand& quicksand);

	virtual void on_idle();

protected:
	t_quicksand& m_quicksand;
}; // SIZE(t_quicksand_creator, 0x54)

t_quicksand_creator::t_quicksand_creator(t_battlefield& battlefield, t_quicksand& quicksand)
	: t_counted_idle_processor(100000 / (quicksand.get_frames_per_second() * get_combat_animation_speed())),
	  t_counted_animation(battlefield), m_quicksand(quicksand)
{
}

VA(0x007f1a60, 0xa6)
void t_quicksand_creator::on_idle()
{
	int frame = m_quicksand.get_current_frame_num();
	int frame_count = m_quicksand.get_frame_count();

	if (++frame < frame_count)
	{
		m_battlefield.set_current_frame_num(m_quicksand, frame);
		return;
	}

	t_counted_ptr<t_counted_idle_processor> hold = this;

	animation_ended();
	m_quicksand.set_animation(NULL);
	m_battlefield.update_state();
}
}

// The player draws a line with the mouse, as long as the spell power allows.
class t_quicksand_spell : public t_combat_spell
{
public:
	t_quicksand_spell(t_battlefield& battlefield, t_spell spell);
	VA(0x007f1e70, 0x169)
	virtual ~t_quicksand_spell()
	{
		if (m_shader != NULL)
			m_battlefield.remove_object(m_shader.get());
	}

	virtual bool            begin_casting();
	virtual void            begin_remote_casting(t_combat_target_list const& targets);
	virtual bool            can_cast(t_screen_point const& point) const;
	virtual void            execute(t_combat_creature& caster);
	virtual t_action_list   generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double          get_cancel_weight(t_combat_creature const& target) const;
	virtual void            initiate_remote_casting();
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool            left_click(t_screen_point const& point);

protected:
	bool can_cast(t_map_point_2d const& point) const;
	int  count_squares(t_map_point_2d const& cell) const; // that quicksand at the cell would add
	void eliminate_extra_points();
	bool get_map_point(t_screen_point const& point, t_map_point_2d& cell) const;
	bool is_covered(t_map_point_2d const& cell) const;

	t_counted_ptr<t_combat_area_shader> m_shader;
	t_combat_area_shader_map            m_shader_map;
	unsigned char                       m_color;
	bool                                m_is_drawing;
	int                                 m_squares; // so far
	t_screen_point                      m_last_point;
	t_counted_ptr<t_quicksand>          m_quicksand; // only for its size
	t_map_point_2d_list                 m_points;
	t_counted_ptr<t_mouse_window>       m_cursor;
}; // SIZE(t_quicksand_spell, 0xac)

DATA_AT(0x00ac1688)
static t_combat_spell_registration<t_quicksand_spell> const k_quicksand_registration(k_spell_quicksand);

DATA_AT(0x00ac1680)
static t_bitmap_group_cache const k_quicksand_cursor("cursor.combat.quicksand");

VA(0x007f1c40, 0x20b)
t_quicksand_spell::t_quicksand_spell(t_battlefield& battlefield, t_spell spell)
	: t_combat_spell(battlefield, spell), m_shader_map(battlefield.get_size())
{
	t_bitmap_cursor cursor;

	m_quicksand = new t_quicksand(battlefield);
	m_is_drawing = false;
	cursor.create(k_quicksand_cursor.get());
	m_cursor = cursor.window;
	m_color = m_shader_map.add_color(convert_to_16_bit(0xa9, 0x83, 0x4f));
}

bool t_quicksand_spell::begin_casting()
{
	return true;
}

VA(0x007f1fe0, 0xa3)
void t_quicksand_spell::begin_remote_casting(t_combat_target_list const& targets)
{
	t_combat_target_list::const_iterator iterator;

	for (iterator = targets.begin(); iterator != targets.end(); ++iterator)
		m_points.push_back(*iterator->get_position());
	m_battlefield.begin_spell(m_points.back());
}

VA(0x007f2090, 0x13f)
void t_quicksand_spell::initiate_remote_casting()
{
	t_combat_target_list targets;
	// Evidence: set here and again by the loop, as in get_lowest_melee_retaliation. The code of the
	// Chinese edition has room for both.
	t_map_point_2d_list::iterator iterator = m_points.begin();

	for (iterator = m_points.begin(); iterator != m_points.end(); iterator++)
		targets.push_back(t_combat_target(*iterator));
	net_send_spell(targets);
}

VA(0x007f21d0, 0x3f)
bool t_quicksand_spell::can_cast(t_screen_point const& point) const
{
	t_map_point_2d cell;

	if (!get_map_point(point, cell))
		return false;
	return can_cast(cell);
}

double t_quicksand_spell::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x007f2210, 0xae)
bool t_quicksand_spell::can_cast(t_map_point_2d const& point) const
{
	if (!m_battlefield.can_place(*m_quicksand, point))
		return false;

	t_battlefield_cell const& cell = m_battlefield.get_cell(point);

	if (!cell.is_quicksand())
		return true;

	t_combat_object_list const&          objects = cell.get_objects();
	t_combat_object_list::const_iterator iterator = objects.begin();
	t_combat_object_list::const_iterator end = objects.end();

	for (; iterator != end; iterator++)
	{
		if ((*iterator)->is_quicksand() && (*iterator)->get_cell_position() == point)
			return false;
	}
	return true;
}

VA(0x007f22c0, 0x2a3)
void t_quicksand_spell::execute(t_combat_creature& caster)
{
	t_map_point_2d_list::iterator      iterator = m_points.begin();
	t_map_point_2d_list::iterator      end = m_points.end();
	t_counted_ptr<t_quicksand>         quicksand;
	t_counted_ptr<t_quicksand_creator> animation;
	t_battlefield&                     battlefield = m_battlefield;
	t_combat_action_message            message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	pay_cost();
	play_sound();
	for (; iterator != end; iterator++)
	{
		quicksand = new t_quicksand(m_battlefield);
		battlefield.place_object(quicksand, *iterator << k_subcell_shift);
		animation = new t_quicksand_creator(m_battlefield, *quicksand);
		animation->display_action_message(message);
		quicksand->set_animation(animation.get());
	}
	battlefield.get_data_cache().clear_terrain_maps();
}

t_combat_spell::t_action_list t_quicksand_spell::generate_combat_ai_action_list(t_combat_ai& ai)
{
	return t_action_list();
}

VA(0x007f25d0, 0x81)
bool t_quicksand_spell::is_covered(t_map_point_2d const& cell) const
{
	if (m_battlefield.get_cell(cell).is_quicksand())
		return true;

	t_map_point_2d_list::const_iterator iterator = m_points.begin();
	t_map_point_2d_list::const_iterator end = m_points.end();
	t_map_point_2d                      offset;
	int                                 size = m_quicksand->get_footprint_size();

	for (; iterator != end; iterator++)
	{
		offset = cell - *iterator;

		if (offset.column >= 0 && offset.row >= 0 && offset.column < size && offset.row < size)
			return true;
	}
	return false;
}

VA(0x007f2660, 0x79)
int t_quicksand_spell::count_squares(t_map_point_2d const& cell) const
{
	t_map_point_2d offset;
	int            size = m_quicksand->get_footprint_size();
	int            result = 0;

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!is_covered(cell + offset))
				result++;
		}
	}
	return result;
}

// Takes away those that lie on the others as a whole.
void t_quicksand_spell::eliminate_extra_points()
{
	t_map_point_2d_list::iterator current;
	t_map_point_2d_list::iterator iterator = m_points.begin();
	t_map_point_2d                point;

	while (iterator != m_points.end())
	{
		current = iterator;
		iterator++;
		point = *current;
		m_points.erase(current);
		if (count_squares(point) > 0)
			m_points.insert(iterator, point);
	}
}

DATA_AT(0x00ac1668)
static t_external_string const k_text_cast_here("cast_here.spells");

// Retail bug: the text says that the size goes by the level of the caster. It is 20 cells at every
// level; only more Nature Magic makes it larger.
VA(0x007f27f0, 0x5da)
t_mouse_window* t_quicksand_spell::mouse_move(t_screen_point const& point, std::string& help_text)
{
	if (!can_cast(point))
		return m_battlefield.get_blocked_cursor();
	if (!m_is_drawing)
	{
		help_text = replace_spell_keywords(k_text_cast_here, *m_caster, m_spell, NULL);
		return m_battlefield.get_spell_cursor();
	}

	t_map_point_2d last = m_points.back();
	t_map_point_2d cell;
	t_screen_point distance;

	help_text = replace_spell_keywords(k_text_cast_here, *m_caster, m_spell, NULL);

	distance = point - m_last_point;

	int width = m_battlefield.get_model_scale() * 32.0;

	if (abs(distance.x) < width && abs(distance.y) < width / 2
	    && (abs(distance.x) < width / 2 || abs(distance.y) < width / 4))
		return m_cursor;
	get_map_point(point, cell);
	if (std::find(m_points.begin(), m_points.end(), cell) != m_points.end())
		return m_cursor;

	t_map_point_2d offset = cell - last;
	t_map_point_2d current;
	t_map_point_2d sum(0, 0);
	int            steps = abs(offset.row);

	if (steps < abs(offset.column))
		steps = abs(offset.column);

	int power = m_caster->get_spell_power(m_spell);
	int i;

	for (i = 0; i < steps; i++)
	{
		// Retail bug: this gives the same cell in each step, the sum is not used.
		sum += offset;
		current = offset / steps + last;
		if (!can_cast(current))
			continue;
		if (std::find(m_points.begin(), m_points.end(), current) != m_points.end())
			continue;

		int squares = count_squares(current);

		if (squares == 0)
			continue;
		m_points.push_back(current);
		m_squares += squares;
		eliminate_extra_points();
		if (m_squares >= power)
		{
			m_battlefield.begin_spell(m_points.back());
			help_text = "";
			if (m_shader != NULL)
				m_battlefield.remove_object(m_shader.get());
			return m_battlefield.get_normal_cursor();
		}
		if (m_shader == NULL)
		{
			m_shader = new t_combat_area_shader(&m_battlefield);
			m_shader->set_alpha(m_battlefield, 13);
			m_battlefield.place_object(m_shader.get(), t_map_point_3d(0, 0, 0));
		}
		m_shader_map.set(current, m_color);
		m_shader->set_area(m_shader_map, m_battlefield);
	}
	m_last_point = point;
	return m_cursor;
}

VA(0x007f2dd0, 0x134)
bool t_quicksand_spell::left_click(t_screen_point const& point)
{
	if (m_is_drawing)
		return false;
	if (!can_cast(point))
		return false;

	t_map_point_2d cell;

	get_map_point(point, cell);
	m_squares = count_squares(cell);
	m_points.push_back(cell);
	m_last_point = point;
	m_battlefield.get_window()->set_cursor(m_cursor);
	m_is_drawing = true;
	return true;
}

VA(0x007f2f10, 0x11f)
bool t_quicksand_spell::get_map_point(t_screen_point const& point, t_map_point_2d& cell) const
{
	if (!m_battlefield.cell_hit_test(point, cell))
		return false;

	int size = m_quicksand->get_footprint_size();

	cell.row -= (size - 1) / 2;
	cell.column -= (size - 1) / 2;
	if ((size & 1) == 0)
	{
		t_map_point_3d center = m_battlefield.get_cell_center(cell);
		t_screen_point center_point;

		center_point = m_battlefield.subcell_to_screen_point(center);
		if (center_point.y < point.y)
		{
			cell.column--;
			cell.row--;
		}
	}
	return m_battlefield.is_valid(cell);
}
