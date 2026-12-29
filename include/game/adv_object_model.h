// An object of the adventure map as the artists made it: its picture, the cells it covers
// and how one gets past them.
//
// Evidence: the debug map has the names of the classes and functions. The members are named after
// the functions that give them back, and stand in the order of the alphabet.
//
// In the debug build this header read <iostream> first. With it here, the units that read the
// header have as many initializers as there; Complete's units have none of <iostream>.
#ifndef ADV_OBJECT_MODEL_H
#define ADV_OBJECT_MODEL_H

#include "adv_object_image.h"
#include "adv_object_type.h"
#include "footprint.h"
#include "map_point_2d.h"
#include "resource_traits.h"
#include "screen_point.h"
#include "shared_ptr.h"

#include <assert.h>
#include <streambuf>
#include <vector>

// Whether the object lies flat on the ground.
enum t_adv_object_flatness
{
	k_adv_object_flat_nowhere,
	k_adv_object_flat_where_impassable,
	k_adv_object_flat_everywhere,
	k_adv_object_flatness_count
};

// The cells, whatever the picture is.
//
// Edges and corners stand around the cells: a row of cells has one left edge
// more than cells, and so on.
class t_adv_object_model_base_base : public t_footprint
{
public:
	t_adv_object_model_base_base()
		: m_cells_impassable(1, false), m_flag_offset(0, 0), m_flatness(k_adv_object_flat_where_impassable),
		  m_frames_per_second(10), m_has_flag(false), m_left_edge_blocked(4, false), m_left_edge_triggers(2, false),
		  m_right_edge_blocked(4, false), m_right_edge_triggers(2, false), m_size(1, 1), m_vertex_heights(4, 0)
	{
	}
	virtual ~t_adv_object_model_base_base();

	virtual bool          are_any_cells_flat() const;
	virtual bool          are_any_cells_impassable() const;
	t_screen_point const& get_flag_offset() const
	{
		assert(m_has_flag);
		return m_flag_offset;
	}
	int get_frames_per_second() const
	{
		return m_frames_per_second;
	}
	t_qualified_adv_object_type const& get_qualified_type() const
	{
		return m_qualified_type;
	}
	virtual t_map_point_2d get_size() const;
	virtual int            get_vertex_height(t_map_point_2d const& point) const;
	bool                   has_flag() const
	{
		return m_has_flag;
	}
	virtual bool is_cell_flat(t_map_point_2d const& point) const;
	virtual bool is_cell_impassable(t_map_point_2d const& point) const;
	virtual bool is_left_edge_blocked(t_map_point_2d const& point, bool on_ground) const;
	virtual bool is_left_edge_trigger(t_map_point_2d const& point) const;
	virtual bool is_right_edge_blocked(t_map_point_2d const& point, bool on_ground) const;
	virtual bool is_right_edge_trigger(t_map_point_2d const& point) const;
	virtual bool is_trigger_cell(t_map_point_2d const& point) const;
	void         resize(t_map_point_2d const& size);
	void         set_left_edge_blocked(t_map_point_2d const& point, bool on_ground, bool blocked);
	void         set_right_edge_blocked(t_map_point_2d const& point, bool on_ground, bool blocked);
	void         set_vertex_height(t_map_point_2d const& point, int height);

protected:
	bool read(std::streambuf& stream, int version);
	bool write(std::streambuf& stream) const;

private:
	bool are_any_cells_impassable_impl() const;
	int  get_blocked_left_edge_index(t_map_point_2d const& point, bool on_ground) const;
	int  get_blocked_right_edge_index(t_map_point_2d const& point, bool on_ground) const;
	bool is_cell_impassable_impl(t_map_point_2d const& point) const;
	bool is_left_edge_trigger_impl(t_map_point_2d const& point) const;
	bool is_right_edge_trigger_impl(t_map_point_2d const& point) const;
	bool write_footprint(std::streambuf& stream) const;

	std::vector<bool>           m_cells_impassable;
	t_screen_point              m_flag_offset;
	t_adv_object_flatness       m_flatness;
	int                         m_frames_per_second;
	bool                        m_has_flag;
	std::vector<bool>           m_left_edge_blocked; // two flags for each edge
	std::vector<bool>           m_left_edge_triggers;
	t_qualified_adv_object_type m_qualified_type;
	std::vector<bool>           m_right_edge_blocked; // two flags for each edge
	std::vector<bool>           m_right_edge_triggers;
	t_map_point_2d              m_size;
	std::vector<unsigned char>  m_vertex_heights;
};

inline t_adv_object_model_base_base::~t_adv_object_model_base_base()
{
}

template <class t_image> class t_adv_object_model_base : public t_adv_object_model_base_base
{
public:
	t_adv_object_model_base();
	t_adv_object_model_base(t_shared_ptr<t_image> image, t_adv_object_model_base_base const& other);

	t_image const& get_image() const;
	void           set_image(t_shared_ptr<t_image> image);

private:
	t_shared_ptr<t_image> m_image_ptr;
};

template <class t_image>
t_adv_object_model_base<t_image>::t_adv_object_model_base()
{
}

template <class t_image>
t_adv_object_model_base<t_image>::t_adv_object_model_base(t_shared_ptr<t_image> image, t_adv_object_model_base_base const& other)
	: t_adv_object_model_base_base(other), m_image_ptr(image)
{
}

template <class t_image>
t_image const& t_adv_object_model_base<t_image>::get_image() const
{
	assert(m_image_ptr.get() != 0);
	return *m_image_ptr;
}

template <class t_image>
void t_adv_object_model_base<t_image>::set_image(t_shared_ptr<t_image> image)
{
	m_image_ptr = image;
}

// As the files have it.
class t_adv_object_model_24 : public t_adv_object_model_base<t_adv_object_image_24>
{
public:
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

template <>
class t_resource_traits<t_adv_object_model_24>
{
public:
	static char const prefix[];
	static char const extension[];
};

// In the colors of the screen.
class t_adv_object_model : public t_adv_object_model_base<t_adv_object_image>
{
public:
	t_adv_object_model(t_adv_object_model_24 const& other);
}; // SIZE(t_adv_object_model, 0x98)

inline bool read(std::streambuf& stream, t_adv_object_model_24& model)
{
	return model.read(stream);
}

#endif
