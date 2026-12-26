#include "precompiled.h"

// Chosen for the match, not proven: the place of this line among the others.
#include "battlefield.h"
#include "attackable_obstacle.h"
#include "battlefield_size.h"
#include "combat_reader.h"
#include "compound_object_model.h"
#include "external_string.h"
#include "format_string.h"
#include "pixel_24.h"
#include "stationary_combat_object.h"
#include "streambuf_operators.h"

VA(0x00556240, 0x10b)
t_attackable_obstacle::t_attackable_obstacle(t_combat_object_model_cache const& cache, int hit_points)
	: t_compound_object(cache)
{
	m_hit_points = hit_points;
	m_wounds = 0;
}

VA(0x00556550, 0x17)
int t_attackable_obstacle::get_total_hits(bool permanent, t_spell ignored_spell) const
{
	return m_hit_points - m_wounds;
}

VA(0x00556570, 0x1e)
bool t_attackable_obstacle::is_alive() const
{
	return m_hit_points > m_wounds;
}

VA(0x00556590, 0x7)
t_abstract_combat_object const* t_attackable_obstacle::get_const_object() const
{
	return m_center_segment;
}

VA(0x005565a0, 0x177)
t_combat_object_list t_attackable_obstacle::get_objects() const
{
	t_combat_object_list result;
	int                  i;

	for (i = 0; i < m_segments.size(); i++)
		result.push_back(m_segments[i]);
	return result;
}

float t_attackable_obstacle::get_defense_basic(bool ranged) const
{
	return 1.0f;
}

float t_attackable_obstacle::get_defense_bonus(bool ranged) const
{
	return 1.0f;
}

VA(0x00556720, 0xac)
bool t_attackable_obstacle::read(t_combat_reader& reader)
{
	if (!t_compound_object::read(reader))
		return false;

	std::streambuf& stream = reader.get_stream();

	m_center_segment = reader.read_stationary_object();
	m_wounds = get<unsigned short>(stream);
	m_hit_points = get<unsigned short>(stream);
	return true;
}

VA(0x005567d0, 0xa5)
bool t_attackable_obstacle::write(t_combat_writer& writer) const
{
	if (!t_compound_object::write(writer))
		return false;

	std::streambuf& stream = writer.get_stream();

	writer.write(m_center_segment);
	put<unsigned short>(stream, m_wounds);
	put<unsigned short>(stream, m_hit_points);
	return true;
}

// Also looks for the segment in the middle. With an odd number of segments in a direction one is
// left out before the half is taken: three of 2 cells are 6 cells long, and the middle one
// begins at (6 - 2) / 2 = 2.
VA(0x00556880, 0xc8)
void t_attackable_obstacle::place(t_battlefield& battlefield, t_map_point_2d const& position)
{
	t_map_point_2d center;
	t_map_point_2d size;
	t_map_point_2d cell = position >> 4;
	int            segment_size;
	int            i;

	t_compound_object::place(battlefield, position);
	size = m_model->get_footprint_size();
	// Chosen for the match, not proven: the debug build has 18 bytes more between here and the
	// loop, as three numbers kept in locals have; which ones, and the names, are ours.
	int length = m_segments[0]->get_footprint_size();

	segment_size = length;

	int columns = size.column / segment_size;

	if (columns & 1)
		size.column -= segment_size;
	center.column = cell.column + (size.column >> 1);

	int rows = size.row / segment_size;

	if (rows & 1)
		size.row -= segment_size;
	center.row = cell.row + (size.row >> 1);
	for (i = 0; i < m_segments.size(); i++)
	{
		cell = m_segments[i]->get_cell_position();
		if (cell == center)
			break;
	}
	assert(i < m_segments.size());
	m_center_segment = m_segments[i];
	battlefield.added(this);
}

VA(0x00556950, 0x3f)
void t_attackable_obstacle::fade_in(t_battlefield& battlefield, int alpha, t_combat_action_message const& message)
{
	int i;

	for (i = 0; i < m_segments.size(); i++)
		m_segments[i]->fade_in(battlefield, alpha, message);
}

VA(0x00556990, 0x27)
void t_attackable_obstacle::remove(t_battlefield& battlefield)
{
	if (m_is_removed)
		return;
	battlefield.removed(this);
	t_compound_object::remove(battlefield);
}

VA(0x005569c0, 0x119)
void t_attackable_obstacle::apply_damage(t_battlefield& battlefield, bool show)
{
	int damage = get_new_damage();

	if (damage == 0)
		return;

	std::string text = format_string("-%i", m_new_damage);

	m_wounds += m_new_damage;
	m_new_damage = 0;
	battlefield.add_text(*m_center_segment, text, t_pixel_24(255, 255, 255), k_message_icon_none);
	if (m_wounds >= m_hit_points)
	{
		int i;

		for (i = 0; i < m_segments.size(); i++)
			m_segments[i]->fade_out(battlefield, m_damage_message);
	}
	m_damage_message.clear();
}

static t_external_string const k_text_rock("rock.combat");

VA(0x00556bf0, 0x14b)
std::string t_attackable_obstacle::get_object_name() const
{
	return k_text_rock;
}
