#include "precompiled.h"
#include "stationary_combat_object.h"

#include "attackable_obstacle.h"
#include "battlefield.h"
#include "battlefield_size.h"
#include "combat_reader.h"
#include "compound_object.h"
#include "compound_object_model.h"
#include "streambuf_operators.h"
#include "strip_resource_name.h"

#include <iostream>

static int const k_stationary_object_version = 1;

VA(0x00876520, 0x1c1)
t_stationary_combat_object::t_stationary_combat_object(t_battlefield& battlefield, t_combat_object_model_cache const& cache,
                                                       bool has_id)
	: t_abstract_combat_object(&battlefield), t_idle_processor(1, k_minimum_idle_delay), m_battlefield(battlefield)
{
	m_model = cache.get();
	m_model_name = cache.get_name();
	assert(m_model->get_segments().size() == 1);
	m_segment = m_model->get_segments().front();
	m_frame = 0;
	assert(m_segment != NULL);
	if (m_segment->get_frame_count() > 1)
	{
		set_delay(m_segment->get_ticks_per_frame());
		resume_idle_processing();
	}
	if (has_id)
		m_id = m_battlefield.get_new_stationary_object_id();
	else
		m_id = k_no_stationary_object_id;
}

VA(0x008766f0, 0x10d)
t_stationary_combat_object::t_stationary_combat_object(t_battlefield& battlefield, t_compound_object* object)
	: t_abstract_combat_object(&battlefield), t_idle_processor(1, k_minimum_idle_delay), m_battlefield(battlefield)
{
	m_compound_object = object;
	m_segment = NULL;
	m_frame = 0;
	m_id = m_battlefield.get_new_stationary_object_id();
}

VA(0x00876800, 0x165)
t_stationary_combat_object::~t_stationary_combat_object()
{
}

// Dead in retail (never called): only an assert asks.
bool t_stationary_combat_object::can_be_destroyed() const
{
	return m_segment->can_be_destroyed();
}

t_combat_object_type t_stationary_combat_object::get_object_type() const
{
	return k_combat_object_stationary;
}

VA(0x00876970, 0x1b0)
void t_stationary_combat_object::draw_shadow_to(unsigned long time, t_screen_rect const& source,
                                                t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const
{
	m_segment->draw_shadow_to(m_frame, source, bitmap, position, get_alpha());
}

VA(0x00876b20, 0x176)
void t_stationary_combat_object::draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
                                                t_screen_point const& position) const
{
	m_segment->draw_shadow_to(m_frame, bitmap, position, get_alpha());
}

VA(0x00876ca0, 0x1af)
void t_stationary_combat_object::draw_to(unsigned long time, t_screen_rect const& source,
                                         t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const
{
	m_segment->draw_to(m_frame, source, bitmap, position, get_alpha());
}

VA(0x00876e50, 0x175)
void t_stationary_combat_object::draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
                                         t_screen_point const& position) const
{
	m_segment->draw_to(m_frame, bitmap, position, get_alpha());
}

VA(0x00876fd0, 0x48)
bool t_stationary_combat_object::can_be_attacked() const
{
	t_attackable_obstacle const* obstacle = dynamic_cast<t_attackable_obstacle const*>(m_compound_object.get());

	if (obstacle == NULL)
		return false;
	if (is_underlay())
		return false;
	return obstacle->is_alive();
}

VA(0x00877020, 0x23)
bool t_stationary_combat_object::is_permanent() const
{
	t_attackable_obstacle const* obstacle = dynamic_cast<t_attackable_obstacle const*>(m_compound_object.get());

	return obstacle == NULL;
}

VA(0x00877050, 0x1e)
t_attackable_object* t_stationary_combat_object::get_attackable_object()
{
	return dynamic_cast<t_attackable_obstacle*>(m_compound_object.get());
}

VA(0x00877070, 0x7)
t_compound_object* t_stationary_combat_object::get_compound_object() const
{
	return m_compound_object;
}

VA(0x00877080, 0xd)
int t_stationary_combat_object::get_footprint_size() const
{
	return m_segment->get_footprint_size();
}

VA(0x00877090, 0xa)
int t_stationary_combat_object::get_height() const
{
	return m_segment->get_height();
}

VA(0x008770a0, 0x2c)
t_screen_rect t_stationary_combat_object::get_rect() const
{
	return m_segment->get_rect();
}

VA(0x008770d0, 0x109)
t_screen_rect t_stationary_combat_object::get_rect(unsigned long time) const
{
	return m_segment->get_rect(m_frame);
}

VA(0x008771e0, 0x2c)
t_screen_rect t_stationary_combat_object::get_shadow_rect() const
{
	return m_segment->get_shadow_rect();
}

VA(0x00877210, 0x10a)
t_screen_rect t_stationary_combat_object::get_shadow_rect(unsigned long time) const
{
	return m_segment->get_shadow_rect(m_frame);
}

VA(0x00877320, 0xd3)
bool t_stationary_combat_object::hit_test(unsigned long time, t_screen_point const& point) const
{
	return m_segment->hit_test(m_frame, point);
}

VA(0x00877400, 0xa)
bool t_stationary_combat_object::blocks_movement() const
{
	return m_segment->blocks_movement();
}

VA(0x00877410, 0x2e)
bool t_stationary_combat_object::is_animated() const
{
	return m_segment->get_frame_count() > 1;
}

VA(0x00877440, 0x1b)
bool t_stationary_combat_object::is_underlay() const
{
	if (m_compound_object != NULL)
		return m_compound_object->is_underlay();
	return m_segment->is_underlay();
}

VA(0x00877460, 0xd)
bool t_stationary_combat_object::obscures_vision() const
{
	return m_segment->obscures_vision();
}

bool t_stationary_combat_object::needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	return false;
}

VA(0x00877470, 0x23)
void t_stationary_combat_object::set_frame(int frame)
{
	m_battlefield.invalidate(*this);
	m_frame = frame;
	m_battlefield.invalidate(*this);
}

VA(0x008774a0, 0x4e)
void t_stationary_combat_object::increment_frame()
{
	m_battlefield.invalidate(*this);
	m_frame++;

	int frame_count = m_segment->get_frame_count();

	if (m_frame >= frame_count)
		m_frame = 0;
	m_battlefield.invalidate(*this);
}

VA(0x008774f0, 0x4f)
void t_stationary_combat_object::on_idle()
{
	increment_frame();
}

VA(0x00877540, 0x16)
void t_stationary_combat_object::on_removed()
{
	if (m_compound_object != NULL)
		m_compound_object->remove(m_battlefield);
}

VA(0x00877560, 0xa)
bool t_stationary_combat_object::hinders_movement() const
{
	return m_segment->hinders_movement();
}

VA(0x00877570, 0xd)
t_obstacle_type t_stationary_combat_object::get_obstacle_type() const
{
	return m_segment->get_type();
}

VA(0x00877580, 0x30)
int t_stationary_combat_object::get_depth() const
{
	int depth = t_abstract_combat_object::get_depth();

	if (get_obstacle_type() == k_obstacle_castle_gate && is_underlay())
		depth += k_underlay_depth;
	return depth;
}

VA(0x008775b0, 0x2c6)
bool t_stationary_combat_object::read(t_combat_reader& reader)
{
	std::streambuf& stream = reader.get_stream();
	int             version = get<unsigned short>(stream);

	if (version < 0 || version > k_stationary_object_version)
		return false;
	if (!read_data(stream, reader.get_version()))
		return false;

	t_battlefield& battlefield = reader.get_battlefield();

	m_frame = get<short>(stream);
	if (!read_string16(stream, m_model_name))
		return false;
	if (!m_model_name.empty())
	{
		t_combat_object_model_cache cache;

		cache = get_combat_object_model_cache(m_model_name, battlefield.get_model_scale());
		m_model_name = cache.get_name();
		m_model = cache.get();
		m_frame = 0;
		m_segment = m_model->get_segments().front();
		if (m_segment->get_frame_count() > 1)
		{
			set_delay(m_segment->get_ticks_per_frame());
			resume_idle_processing();
		}
	}
	m_compound_object = reader.read_compound_object();
	if (version < 1)
		m_id = m_battlefield.get_new_stationary_object_id();
	else
		m_id = get<unsigned long>(stream);
	return true;
}

VA(0x00877880, 0x215)
bool t_stationary_combat_object::write(t_combat_writer& writer) const
{
	std::streambuf& stream = writer.get_stream();

	put<short>(stream, k_stationary_object_version);
	if (!write_data(stream))
		return false;
	put<short>(stream, m_frame);

	std::string name = m_model_name;

	if (!name.empty())
		name = strip_type_and_extension(name);
	write_string16(stream, name);
	writer.write(m_compound_object);
	put(stream, m_id);
	return true;
}

VA(0x00877aa0, 0x3a)
void t_stationary_combat_object::place_during_read(t_battlefield& battlefield)
{
	if (m_compound_object != NULL)
		m_compound_object->place_segment(battlefield, this);
	else
		battlefield.place_object(this, get_position());
}

// Evidence: folded with other empty functions. The function stands in the debug map, last in the
// file, and in the table of the Mac version. Its three calls there are a comparison of a counted
// pointer with 0, an assertion and the check of the stack. That it is m_segment is our reading:
// m_compound_object is NULL for an object that stands alone.
void t_stationary_combat_object::on_placed()
{
	assert(m_segment != NULL);
}
