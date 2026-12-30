#include "precompiled.h"

#include "adv_object_model.h"

#include "adv_object_image_visitor.h"
#include "overlay_adv_object_image.h"
#include "resource_traits.h"
#include "screen_point.h"
#include "streambuf_operators.h"
#include "underlay_adv_object_image.h"

#include <algorithm>
#include <assert.h>
#include <memory>

DATA_AT(0x00976698)
char const t_resource_traits<t_adv_object_model_24>::prefix[] = "adv_object";
DATA_AT(0x009766a4)
char const t_resource_traits<t_adv_object_model_24>::extension[] = "psd";

namespace
{
	int const k_version_with_type = 2;
	int const k_version_with_footprint_version = 3;
	int const k_version_with_flatness = 4;
	int const k_version_with_flag = 5;
	int const k_version_with_blocked_edges = 6; // and with the heights of the vertices
	int const k_version = k_version_with_blocked_edges;
	int const k_footprint_version = 1;

	enum t_adv_object_image_type
	{
		k_overlay_image,
		k_underlay_image,
		k_image_type_count
	};

	// Dead in retail (never used).
	class t_adv_object_image_writer : public t_adv_object_image_visitor_24
	{
	public:
		bool operator()(std::streambuf& stream, t_adv_object_image_24 const& image);

	private:
		virtual void visit(t_overlay_adv_object_image_24 const& image);
		virtual void visit(t_underlay_adv_object_image_24 const& image);

		std::streambuf* m_stream;
		bool            m_result;
	};
}

bool t_adv_object_image_writer::operator()(std::streambuf& stream, t_adv_object_image_24 const& image)
{
	m_result = false;
	m_stream = &stream;
	image.accept(*this);
	return m_result;
}

void t_adv_object_image_writer::visit(t_underlay_adv_object_image_24 const& image)
{
	try
	{
		put<signed char>(*m_stream, k_underlay_image);
		m_result = image.write(*m_stream);
	}
	catch (t_streambuf_write_failure const&)
	{
	}
}

void t_adv_object_image_writer::visit(t_overlay_adv_object_image_24 const& image)
{
	try
	{
		put<signed char>(*m_stream, k_overlay_image);
		m_result = image.write(*m_stream);
	}
	catch (t_streambuf_write_failure const&)
	{
	}
}

// The picture of a model of the given version, or nothing. Before version 1 the picture
// has no version of its own.
namespace
{
	VA(0x0044cab0, 0x1fc)
	std::auto_ptr<t_adv_object_image_24> reconstruct_adv_object_image(std::streambuf& stream, int version)
	{
		t_adv_object_image_type type = static_cast<t_adv_object_image_type>(get<signed char>(stream));

		if (type < 0 || type >= k_image_type_count)
			return std::auto_ptr<t_adv_object_image_24>(NULL);

		std::auto_ptr<t_adv_object_image_24> result;

		switch (type)
		{
		case k_underlay_image:
		{
			std::auto_ptr<t_underlay_adv_object_image_24> image(new t_underlay_adv_object_image_24);
			bool                                          ok;

			if (version >= 1)
				ok = image->read(stream);
			else
				ok = image->read_version(stream, 0);
			if (ok)
				result = std::auto_ptr<t_adv_object_image_24>(image.release());
			break;
		}
		case k_overlay_image:
		{
			std::auto_ptr<t_overlay_adv_object_image_24> image(new t_overlay_adv_object_image_24);
			bool                                         ok;

			if (version >= 1)
				ok = image->read(stream);
			else
				ok = image->read_version(stream, 0);
			if (ok)
				result = std::auto_ptr<t_adv_object_image_24>(image.release());
			break;
		}
		}
		return result;
	}
}

inline bool t_adv_object_model_base_base::are_any_cells_impassable_impl() const
{
	return std::find(m_cells_impassable.begin(), m_cells_impassable.end(), true) != m_cells_impassable.end();
}

// The places of the cells, edges and corners in their arrays, for 2 rows and 3 columns. The cells
// (C) and the left edges (L) stand column by column, the right edges (R) and the heights of the
// corners row by row:
//
//      column     0         1         2
//             0---R0----1---R1----2---R2----3
//      row 0  L0   C0   L2   C2   L4   C4   L6
//             4---R3----5---R4----6---R5----7
//      row 1  L1   C1   L3   C3   L5   C5   L7
//             8---R6----9---R7---10---R8---11
//
// On the map the picture is turned, so that corner 0 is on top and L0 is the upper left edge of the
// first cell. For what blocks an edge there are two flags, at twice its number: first on a bridge,
// then on the ground.
inline bool t_adv_object_model_base_base::is_cell_impassable_impl(t_map_point_2d const& point) const
{
	assert(point.row >= 0 && point.row < m_size.row);
	assert(point.column >= 0 && point.column < m_size.column);
	return m_cells_impassable[m_size.row * point.column + point.row];
}

inline bool t_adv_object_model_base_base::is_left_edge_trigger_impl(t_map_point_2d const& point) const
{
	assert(point.row >= 0 && point.row < m_size.row);
	assert(point.column >= 0 && point.column <= m_size.column);
	return m_left_edge_triggers[m_size.row * point.column + point.row];
}

inline bool t_adv_object_model_base_base::is_right_edge_trigger_impl(t_map_point_2d const& point) const
{
	assert(point.row >= 0 && point.row <= m_size.row);
	assert(point.column >= 0 && point.column < m_size.column);
	return m_right_edge_triggers[m_size.column * point.row + point.column];
}

inline int t_adv_object_model_base_base::get_blocked_left_edge_index(t_map_point_2d const& point, bool on_ground) const
{
	assert(point.row >= 0 && point.row < m_size.row);
	assert(point.column >= 0 && point.column <= m_size.column);
	return (m_size.row * point.column + point.row) * 2 + on_ground;
}

inline int t_adv_object_model_base_base::get_blocked_right_edge_index(t_map_point_2d const& point, bool on_ground) const
{
	assert(point.row >= 0 && point.row <= m_size.row);
	assert(point.column >= 0 && point.column < m_size.column);
	return (m_size.column * point.row + point.column) * 2 + on_ground;
}

VA(0x0044ccb0, 0x32)
bool t_adv_object_model_base_base::are_any_cells_flat() const
{
	switch (m_flatness)
	{
	case k_adv_object_flat_nowhere:
		return false;
	case k_adv_object_flat_where_impassable:
		return are_any_cells_impassable_impl();
	case k_adv_object_flat_everywhere:
		return true;
	}
	return false;
}

VA(0x0044ccf0, 0x1e)
bool t_adv_object_model_base_base::are_any_cells_impassable() const
{
	return are_any_cells_impassable_impl();
}

VA(0x0044cd10, 0x12)
t_map_point_2d t_adv_object_model_base_base::get_size() const
{
	return m_size;
}

VA(0x0044cd30, 0x32)
bool t_adv_object_model_base_base::is_cell_flat(t_map_point_2d const& point) const
{
	assert(point.row >= 0 && point.row < m_size.row);
	assert(point.column >= 0 && point.column < m_size.column);

	switch (m_flatness)
	{
	case k_adv_object_flat_nowhere:
		return false;
	case k_adv_object_flat_where_impassable:
		return is_cell_impassable_impl(point);
	case k_adv_object_flat_everywhere:
		return true;
	}
	return false;
}

VA(0x0044cd70, 0x1a)
bool t_adv_object_model_base_base::is_cell_impassable(t_map_point_2d const& point) const
{
	return is_cell_impassable_impl(point);
}

VA(0x0044cd90, 0x1a)
bool t_adv_object_model_base_base::is_left_edge_trigger(t_map_point_2d const& point) const
{
	return is_left_edge_trigger_impl(point);
}

VA(0x0044cdb0, 0x1a)
bool t_adv_object_model_base_base::is_right_edge_trigger(t_map_point_2d const& point) const
{
	return is_right_edge_trigger_impl(point);
}

// Whether a step into the cell sets the object off: over an edge of the object, or over any edge if
// the cell itself is impassable.
VA(0x0044cdd0, 0xc4)
bool t_adv_object_model_base_base::is_trigger_cell(t_map_point_2d const& point) const
{
	assert(point.row >= 0 && point.row < m_size.row);
	assert(point.column >= 0 && point.column < m_size.column);

	if (is_left_edge_trigger_impl(point) && (point.column == 0 || is_cell_impassable_impl(point)))
		return true;
	if (is_right_edge_trigger_impl(point) && (point.row == 0 || is_cell_impassable_impl(point)))
		return true;
	if (is_left_edge_trigger_impl(t_map_point_2d(point.row, point.column + 1))
	    && (point.column + 1 == m_size.column || is_cell_impassable_impl(point)))
		return true;
	if (is_right_edge_trigger_impl(t_map_point_2d(point.row + 1, point.column))
	    && (point.row + 1 == m_size.row || is_cell_impassable_impl(point)))
		return true;
	return false;
}

// Eight flags in a byte, the lowest bit first.
VA(0x0044d6c0, 0x10c)
static bool read_bool_array(std::streambuf& stream, std::vector<bool>& bits)
{
	std::vector<unsigned char> bytes;
	int                        i;

	bytes.resize((bits.size() + 7) >> 3);
	if (read(stream, &bytes[0], bytes.size()) != bytes.size())
		return false;
	for (i = 0; i < bits.size(); i++)
		bits[i] = (bytes[i >> 3] & (1 << (i & 7))) != 0;
	return true;
}

// The members change even if the end of the file is missing.
VA(0x0044cea0, 0x786)
bool t_adv_object_model_base_base::read(std::streambuf& stream, int version)
{
	t_qualified_adv_object_type type;
	t_map_point_2d              size;
	t_screen_point              flag_offset;
	std::vector<bool>           cells_impassable;
	std::vector<bool>           left_edge_triggers;
	std::vector<bool>           right_edge_triggers;
	t_adv_object_flatness       flatness;
	int                         footprint_version;
	int                         frames_per_second;
	bool                        has_flag;

	if (version > k_version)
		return false;
	try
	{
		frames_per_second = get<unsigned char>(stream);
		if (version >= k_version_with_footprint_version)
		{
			footprint_version = get<unsigned short>(stream);
			if (footprint_version < 0 || footprint_version > k_footprint_version)
				return false;
		}
		else
			footprint_version = 0;
		size.row = get<unsigned short>(stream);
		size.column = get<unsigned short>(stream);

		int left_edge_count = size.row * (size.column + 1);
		int right_edge_count = size.column * (size.row + 1);

		cells_impassable.resize(size.row * size.column);
		left_edge_triggers.resize(left_edge_count);
		right_edge_triggers.resize(right_edge_count);
		m_left_edge_blocked.resize(left_edge_count * 2);
		m_right_edge_blocked.resize(right_edge_count * 2);
		m_vertex_heights.resize((size.row + 1) * (size.column + 1));
		if (!read_bool_array(stream, cells_impassable))
			return false;
		if (footprint_version >= 1)
		{
			if (!read_bool_array(stream, left_edge_triggers))
				return false;
			if (!read_bool_array(stream, right_edge_triggers))
				return false;
		}
		else
		{
			std::vector<bool> unused(cells_impassable.size(), false); // Dead in retail (never read): it has a value for each cell

			if (!read_bool_array(stream, unused))
				return false;
		}
		if (version >= k_version_with_blocked_edges)
		{
			if (!read_bool_array(stream, m_left_edge_blocked))
				return false;
			if (!read_bool_array(stream, m_right_edge_blocked))
				return false;
			::read(stream, &m_vertex_heights[0], m_vertex_heights.size());
		}
		if (version >= k_version_with_type)
			::read(stream, type);
		if (version >= k_version_with_flatness)
		{
			flatness = static_cast<t_adv_object_flatness>(get<unsigned char>(stream));
			if (flatness < 0 || flatness >= k_adv_object_flatness_count)
				return false;
		}
		else if (size.row > 1 || size.column > 1)
			flatness = k_adv_object_flat_where_impassable;
		else
			flatness = k_adv_object_flat_nowhere;
		if (version >= k_version_with_flag)
		{
			has_flag = get<unsigned char>(stream) != 0;
			if (has_flag)
				stream >> flag_offset;
		}
		else
			has_flag = false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	m_frames_per_second = frames_per_second;
	m_qualified_type = type;
	m_flatness = flatness;
	m_has_flag = has_flag;
	m_size = size;
	m_flag_offset = flag_offset;
	cells_impassable.swap(m_cells_impassable);
	left_edge_triggers.swap(m_left_edge_triggers);
	right_edge_triggers.swap(m_right_edge_triggers);
	return true;
}

// Dead in retail (never called). All cells are passable afterwards.
void t_adv_object_model_base_base::resize(t_map_point_2d const& size)
{
	assert(size.row > 0 && size.column > 0);

	std::vector<bool> cells_impassable(size.row * size.column, false);
	int               left_edge_count = size.row * (size.column + 1);
	int               right_edge_count = size.column * (size.row + 1);
	std::vector<bool> left_edge_triggers(left_edge_count, false);
	std::vector<bool> right_edge_triggers(right_edge_count, false);

	m_size = size;
	cells_impassable.swap(m_cells_impassable);
	left_edge_triggers.swap(m_left_edge_triggers);
	right_edge_triggers.swap(m_right_edge_triggers);
	m_left_edge_blocked.resize(left_edge_count * 2);
	m_right_edge_blocked.resize(right_edge_count * 2);
	m_vertex_heights.resize((size.row + 1) * (size.column + 1));
}

// Dead in retail (never called).
bool t_adv_object_model_base_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, m_frames_per_second);
		if (!write_footprint(stream) || !::write(stream, m_qualified_type))
			return false;
		put<unsigned char>(stream, m_flatness);
		put<unsigned char>(stream, m_has_flag);
		if (m_has_flag)
			stream << m_flag_offset;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

static bool write_bool_array(std::streambuf& stream, std::vector<bool> const& bits)
{
	std::vector<unsigned char> bytes((bits.size() + 7) >> 3, 0);
	int                        i;

	for (i = 0; i < bits.size(); i++)
	{
		if (bits[i])
			bytes[i >> 3] |= 1 << (i & 7);
	}
	if (write(stream, &bytes[0], bytes.size()) != bytes.size())
		return false;
	return true;
}

bool t_adv_object_model_base_base::write_footprint(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_footprint_version);
		put<unsigned short>(stream, m_size.row);
		put<unsigned short>(stream, m_size.column);

		// Chosen for the match, not proven: the debug build has 7 bytes here that nothing
		// reads; the name is ours.
		int i = 0;

		if (!write_bool_array(stream, m_cells_impassable))
			return false;
		if (!write_bool_array(stream, m_left_edge_triggers))
			return false;
		if (!write_bool_array(stream, m_right_edge_triggers))
			return false;
		if (!write_bool_array(stream, m_left_edge_blocked))
			return false;
		if (!write_bool_array(stream, m_right_edge_blocked))
			return false;

		::write(stream, &m_vertex_heights[0], m_vertex_heights.size());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x0044d7d0, 0x27)
bool t_adv_object_model_base_base::is_left_edge_blocked(t_map_point_2d const& point, bool on_ground) const
{
	return m_left_edge_blocked[get_blocked_left_edge_index(point, on_ground)];
}

VA(0x0044d800, 0x27)
bool t_adv_object_model_base_base::is_right_edge_blocked(t_map_point_2d const& point, bool on_ground) const
{
	return m_right_edge_blocked[get_blocked_right_edge_index(point, on_ground)];
}

// Dead in retail (never called).
void t_adv_object_model_base_base::set_left_edge_blocked(t_map_point_2d const& point, bool on_ground, bool blocked)
{
	m_left_edge_blocked[get_blocked_left_edge_index(point, on_ground)] = blocked;
}

// Dead in retail (never called).
void t_adv_object_model_base_base::set_right_edge_blocked(t_map_point_2d const& point, bool on_ground, bool blocked)
{
	m_right_edge_blocked[get_blocked_right_edge_index(point, on_ground)] = blocked;
}

VA(0x0044d830, 0x22)
int t_adv_object_model_base_base::get_vertex_height(t_map_point_2d const& point) const
{
	return m_vertex_heights[point.row * (m_size.column + 1) + point.column];
}

// Dead in retail (never called).
void t_adv_object_model_base_base::set_vertex_height(t_map_point_2d const& point, int height)
{
	m_vertex_heights[point.row * (m_size.column + 1) + point.column] = height;
}

VA(0x0044d860, 0x107)
bool t_adv_object_model_24::read(std::streambuf& stream)
{
	int version;

	try
	{
		version = get<unsigned short>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	if (!t_adv_object_model_base_base::read(stream, version))
		return false;

	std::auto_ptr<t_adv_object_image_24> image = reconstruct_adv_object_image(stream, version);

	if (image.get() == NULL)
		return false;
	set_image(image);
	return true;
}

// Dead in retail (never called).
bool t_adv_object_model_24::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	if (!t_adv_object_model_base_base::write(stream))
		return false;

	t_adv_object_image_writer writer;

	return writer(stream, get_image());
}

VA(0x0044d970, 0xb9)
t_adv_object_model::t_adv_object_model(t_adv_object_model_24 const& other)
	: t_adv_object_model_base<t_adv_object_image>(t_shared_ptr<t_adv_object_image>(other.get_image().clone_as_16()), other)
{
}
