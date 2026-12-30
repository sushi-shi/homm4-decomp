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

t_stationary_combat_object::t_stationary_combat_object(t_battlefield& battlefield, t_compound_object* object)
	: t_abstract_combat_object(&battlefield), t_idle_processor(1, k_minimum_idle_delay), m_battlefield(battlefield)
{
	m_compound_object = object;
	m_segment = NULL;
	m_frame = 0;
	m_id = m_battlefield.get_new_stationary_object_id();
}

t_stationary_combat_object::~t_stationary_combat_object()
{
}

// Never called: only an assert asks.
bool t_stationary_combat_object::can_be_destroyed() const
{
	return m_segment->can_be_destroyed();
}

t_combat_object_type t_stationary_combat_object::get_object_type() const
{
	return k_combat_object_stationary;
}

void t_stationary_combat_object::draw_shadow_to(unsigned long time, t_screen_rect const& source,
                                                t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const
{
	m_segment->draw_shadow_to(m_frame, source, bitmap, position, get_alpha());
}

void t_stationary_combat_object::draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
                                                t_screen_point const& position) const
{
	m_segment->draw_shadow_to(m_frame, bitmap, position, get_alpha());
}

void t_stationary_combat_object::draw_to(unsigned long time, t_screen_rect const& source,
                                         t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const
{
	m_segment->draw_to(m_frame, source, bitmap, position, get_alpha());
}

void t_stationary_combat_object::draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
                                         t_screen_point const& position) const
{
	m_segment->draw_to(m_frame, bitmap, position, get_alpha());
}

bool t_stationary_combat_object::can_be_attacked() const
{
	t_attackable_obstacle const* obstacle = dynamic_cast<t_attackable_obstacle const*>(m_compound_object.get());

	if (obstacle == NULL)
		return false;
	if (is_underlay())
		return false;
	return obstacle->is_alive();
}

bool t_stationary_combat_object::is_permanent() const
{
	t_attackable_obstacle const* obstacle = dynamic_cast<t_attackable_obstacle const*>(m_compound_object.get());

	return obstacle == NULL;
}

t_attackable_object* t_stationary_combat_object::get_attackable_object()
{
	return dynamic_cast<t_attackable_obstacle*>(m_compound_object.get());
}

t_compound_object* t_stationary_combat_object::get_compound_object() const
{
	return m_compound_object;
}

int t_stationary_combat_object::get_footprint_size() const
{
	return m_segment->get_footprint_size();
}

int t_stationary_combat_object::get_height() const
{
	return m_segment->get_height();
}

t_screen_rect t_stationary_combat_object::get_rect() const
{
	return m_segment->get_rect();
}

t_screen_rect t_stationary_combat_object::get_rect(unsigned long time) const
{
	return m_segment->get_rect(m_frame);
}

t_screen_rect t_stationary_combat_object::get_shadow_rect() const
{
	return m_segment->get_shadow_rect();
}

t_screen_rect t_stationary_combat_object::get_shadow_rect(unsigned long time) const
{
	return m_segment->get_shadow_rect(m_frame);
}

bool t_stationary_combat_object::hit_test(unsigned long time, t_screen_point const& point) const
{
	return m_segment->hit_test(m_frame, point);
}

bool t_stationary_combat_object::blocks_movement() const
{
	return m_segment->blocks_movement();
}

bool t_stationary_combat_object::is_animated() const
{
	return m_segment->get_frame_count() > 1;
}

bool t_stationary_combat_object::is_underlay() const
{
	if (m_compound_object != NULL)
		return m_compound_object->is_underlay();
	return m_segment->is_underlay();
}

bool t_stationary_combat_object::obscures_vision() const
{
	return m_segment->obscures_vision();
}

bool t_stationary_combat_object::needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	return false;
}

void t_stationary_combat_object::set_frame(int frame)
{
	m_battlefield.invalidate(*this);
	m_frame = frame;
	m_battlefield.invalidate(*this);
}

void t_stationary_combat_object::increment_frame()
{
	m_battlefield.invalidate(*this);
	m_frame++;

	int frame_count = m_segment->get_frame_count();

	if (m_frame >= frame_count)
		m_frame = 0;
	m_battlefield.invalidate(*this);
}

void t_stationary_combat_object::on_idle()
{
	increment_frame();
}

void t_stationary_combat_object::on_removed()
{
	if (m_compound_object != NULL)
		m_compound_object->remove(m_battlefield);
}

bool t_stationary_combat_object::hinders_movement() const
{
	return m_segment->hinders_movement();
}

t_obstacle_type t_stationary_combat_object::get_obstacle_type() const
{
	return m_segment->get_type();
}

int t_stationary_combat_object::get_depth() const
{
	int depth = t_abstract_combat_object::get_depth();

	if (get_obstacle_type() == k_obstacle_castle_gate && is_underlay())
		depth += k_underlay_depth;
	return depth;
}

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

void t_stationary_combat_object::place_during_read(t_battlefield& battlefield)
{
	if (m_compound_object != NULL)
		m_compound_object->place_segment(battlefield, this);
	else
		battlefield.place_object(this, get_position());
}

void t_stationary_combat_object::on_placed()
{
	assert(m_segment != NULL);
}
