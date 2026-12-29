#include "precompiled.h"
#include "battlefield.h"
#include "battlefield_size.h"
#include "combat_reader.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "compound_object.h"
#include "compound_object_model.h"
#include "stationary_combat_object.h"
#include "streambuf_operators.h"
#include "strip_resource_name.h"

static int const k_compound_object_version = 0;

VA(0x00637a90, 0x94)
t_compound_object::t_compound_object()
	: t_idle_processor(1, k_minimum_idle_delay)
{
	m_is_animated = true;
	m_is_removed = false;
}

VA(0x00637c40, 0x96)
t_compound_object::t_compound_object(t_battlefield& battlefield)
	: t_idle_processor(1, k_minimum_idle_delay)
{
	m_is_animated = true;
	m_is_removed = false;
}

VA(0x00637ce0, 0xf5)
t_compound_object::t_compound_object(t_combat_object_model_cache const& cache)
	: t_idle_processor(1, k_minimum_idle_delay), m_model(cache.get())
{
	m_model_name = cache.get_name();
	m_is_animated = true;
	m_is_removed = false;
	m_is_underlay = m_model->get_segments()[0]->is_underlay();
}

t_combat_object_type t_compound_object::get_object_type() const
{
	return k_combat_object_compound;
}

VA(0x00637de0, 0x42)
void t_compound_object::on_idle()
{
	if (!m_is_animated)
	{
		suspend_idle_processing();
		return;
	}

	int count = m_segments.size();

	while (count--)
		m_segments[count]->increment_frame();
}

VA(0x00637e30, 0x161)
void t_compound_object::place(t_battlefield& battlefield, t_map_point_2d const& position)
{
	std::vector<t_counted_ptr<t_object_segment> > const& segments = m_model->get_segments();
	t_map_point_3d                                       position_3d(position, 0);
	t_map_point_2d                                       size = m_model->get_footprint_size();

	position_3d.height = battlefield.compute_terrain_height(position_3d, size);
	m_position = position_3d;

	int count = segments.size();

	m_segments.reserve(count);
	while (count--)
	{
		t_stationary_combat_object* object = new t_stationary_combat_object(battlefield, this);

		place_segment(battlefield, object);
	}
}

VA(0x00637fa0, 0x1de)
void t_compound_object::place_segment(t_battlefield& battlefield, t_stationary_combat_object* object)
{
	std::vector<t_counted_ptr<t_object_segment> > const& segments = m_model->get_segments();
	t_map_point_3d                                       position;
	t_map_point_3d                                       offset;
	t_screen_point                                       screen_position;
	t_screen_point                                       base;
	t_screen_point                                       displacement; // Dead in retail (never used): the debug build has it
	double                                               scale = battlefield.get_model_scale();
	int                                                  index;

	m_is_removed = false;
	base = battlefield.subcell_to_screen_point(m_position);
	index = m_segments.size();
	if (index >= segments.size())
		return;

	t_object_segment* segment = segments[index];

	object->set_segment(segment);
	position = m_position + segment->get_segment_offset();
	offset = t_map_point_3d(segment->get_segment_offset() >> k_subcell_shift, 0);
	screen_position = get_base_point(offset, scale) + base;
	battlefield.place_object(object, position);
	object->set_screen_position(screen_position);
	battlefield.invalidate(*object);
	m_segments.push_back(object);
	if (index == 0 && segment->get_frame_count() > 1)
	{
		set_delay(segment->get_ticks_per_frame());
		if (m_is_animated && !is_active())
			resume_idle_processing();
	}
}

VA(0x00638200, 0xd7)
void t_compound_object::remove(t_battlefield& battlefield)
{
	if (m_is_removed)
		return;

	t_counted_ptr<t_compound_object> keep_alive = this;
	int                              i;

	m_is_removed = true;
	i = m_segments.size();
	while (i--)
		battlefield.remove_object(m_segments[i]);
	m_segments.clear();
}

VA(0x006382e0, 0x34)
void t_compound_object::enable_animation(bool enable)
{
	if (m_is_animated == enable)
		return;
	m_is_animated = enable;
	if (m_is_animated == is_active())
		return;
	if (enable)
		resume_idle_processing();
	else
		suspend_idle_processing();
}

VA(0x00638320, 0x40)
void t_compound_object::set_underlay(t_battlefield& battlefield, bool is_underlay)
{
	int i;

	if (m_is_underlay == is_underlay)
		return;
	m_is_underlay = is_underlay;
	for (i = 0; i < m_segments.size(); i++)
		battlefield.set_drawing_order(*m_segments[i]);
}

VA(0x00638360, 0x241)
bool t_compound_object::read(t_combat_reader& reader)
{
	std::streambuf& stream = reader.get_stream();
	int             version = get<unsigned short>(stream);

	if (version < 0 || version > k_compound_object_version)
		return false;
	m_is_animated = get<unsigned char>(stream) != 0;
	m_is_underlay = get<unsigned char>(stream) != 0;
	if (!read_string16(stream, m_model_name))
		return false;
	if (!m_model_name.empty())
	{
		t_combat_object_model_cache cache;

		cache = get_combat_object_model_cache(m_model_name, reader.get_battlefield().get_model_scale());
		m_model_name = cache.get_name();
		m_model = cache.get();
	}
	m_segments.clear();
	::read(stream, &m_position, sizeof(m_position));
	assert(!m_is_removed);
	return true;
}

VA(0x006385b0, 0x249)
bool t_compound_object::write(t_combat_writer& writer) const
{
	std::streambuf& stream = writer.get_stream();

	put<unsigned short>(stream, k_compound_object_version);
	put<unsigned char>(stream, m_is_animated);
	put<unsigned char>(stream, m_is_underlay);

	std::string name = m_model_name;

	if (!name.empty())
		name = strip_type_and_extension(name);
	if (!write_string16(stream, name))
		return false;
	::write(stream, &m_position, sizeof(m_position));
	return true;
}

VA(0x00638800, 0xf2)
t_map_rect_2d t_compound_object::get_cell_rect() const
{
	if (m_segments.empty())
		return t_map_rect_2d(0, 0, 0, 0);

	t_map_rect_2d result = m_segments[0]->get_cell_rect();
	int           i;

	for (i = 1; i < m_segments.size(); i++)
		result = get_extent(result, m_segments[i]->get_cell_rect());
	return result;
}
