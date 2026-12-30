// An obstacle of the battlefield as the files have it: what the battlefield has
// to know, and the pictures.
//
// Evidence: the map has a virtual table of t_combat_object_model_24 for each of its two bases. The
// debug map has the names of the classes and of the functions that read and change the members; the
// asserts of all of them name this file.
#ifndef COMBAT_OBJECT_MODEL_H
#define COMBAT_OBJECT_MODEL_H

#include <assert.h>
#include <streambuf>

#include "image_sequence.h"
#include "map_point_2d.h"
#include "obstacle_type.h"
#include "resource_traits.h"

// What the battlefield has to know about an obstacle, whatever its pictures are.
class t_combat_object_model_root
{
public:
	enum
	{
		k_min_height = 0,
		k_max_height = 255,
		k_min_frames_per_second = 1,
		k_max_frames_per_second = 100
	};

	t_combat_object_model_root()
		: m_height(k_min_height), m_frames_per_second(10), m_ticks_per_frame(100), m_is_underlay(false)
	{
		m_blocks_movement = false;
		m_can_be_destroyed = false;
		m_can_be_summoned = false;
		m_hinders_movement = false;
		m_obscures_vision = false;
		m_type = k_obstacle_special;
	}
	virtual ~t_combat_object_model_root();

	bool blocks_movement() const
	{
		return m_blocks_movement;
	}
	bool can_be_destroyed() const
	{
		return m_can_be_destroyed;
	}
	bool can_be_summoned() const
	{
		return m_can_be_summoned;
	}
	int get_frames_per_second() const
	{
		return m_frames_per_second;
	}
	int get_height() const
	{
		return m_height;
	}
	int get_ticks_per_frame() const // in milliseconds
	{
		return m_ticks_per_frame;
	}
	t_obstacle_type get_type() const
	{
		return m_type;
	}
	bool hinders_movement() const
	{
		return m_hinders_movement;
	}
	bool is_underlay() const
	{
		return m_is_underlay;
	}
	bool obscures_vision() const
	{
		return m_obscures_vision;
	}
	static void set_combat_has_changed(bool has_changed)
	{
		m_combat_has_changed = has_changed;
	}
	void set_frames_per_second(int new_frames_per_second)
	{
		set_combat_has_changed(true);
		assert(new_frames_per_second >= k_min_frames_per_second && new_frames_per_second <= k_max_frames_per_second);
		m_frames_per_second = new_frames_per_second;
		m_ticks_per_frame = 1000 / new_frames_per_second;
	}
	void set_height(int new_height)
	{
		set_combat_has_changed(true);
		assert(new_height >= k_min_height && new_height <= k_max_height);
		m_height = new_height;
	}
	void set_is_underlay(bool is_underlay)
	{
		set_combat_has_changed(true);
		m_is_underlay = is_underlay;
	}

protected:
	static bool m_combat_has_changed;

	bool            m_blocks_movement;
	bool            m_can_be_destroyed;
	bool            m_can_be_summoned;
	bool            m_hinders_movement;
	int             m_height;
	int             m_frames_per_second;
	bool            m_obscures_vision;
	int             m_ticks_per_frame;
	t_obstacle_type m_type;
	bool            m_is_underlay;
}; // SIZE(t_combat_object_model_root, 0x20)

class t_combat_object_model_base : public t_combat_object_model_root
{
public:
	enum
	{
		k_min_footprint_size = 0,
		k_max_footprint_size = 100
	};

	t_combat_object_model_base()
		: m_footprint_size(0, 0)
	{
	}

	// Version 2 of the properties in a file, with the bytes of each part:
	//
	//     2         1      1         1        1        1          5       2      string
	//     +---------+------+---------+--------+--------+----------+-------+------+---------+
	//     | version | rows | columns | height | frames | underlay | flags | type | keyword |
	//     +---------+------+---------+--------+--------+----------+-------+------+---------+
	//
	// The frames are those of a second. The flags, a byte each: blocks movement, can be destroyed,
	// can be summoned, hinders movement, obscures vision.
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

	t_map_point_2d const& get_footprint_size() const
	{
		return m_footprint_size;
	}
	void set_footprint_rows(int size)
	{
		assert(size >= k_min_footprint_size && size <= k_max_footprint_size);
		m_footprint_size.row = size;
		set_combat_has_changed(true);
	}
	void set_footprint_columns(int size)
	{
		assert(size >= k_min_footprint_size && size <= k_max_footprint_size);
		m_footprint_size.column = size;
		set_combat_has_changed(true);
	}

protected:
	t_map_point_2d m_footprint_size;
}; // SIZE(t_combat_object_model_base, 0x28)

template <>
class t_resource_traits<t_combat_object_model_base>
{
public:
	static char const prefix[];
};

class t_combat_object_model_24 : public t_combat_object_model_base, public t_image_sequence_24
{
public:
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

template <>
class t_resource_traits<t_combat_object_model_24>
{
public:
	static char const prefix[];
	static char const extension[];
};

#endif
