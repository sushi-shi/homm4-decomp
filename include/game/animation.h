// An image that moves: its layers are shown one after the other.
#ifndef ANIMATION_H
#define ANIMATION_H

#include "bitmap_group.h"
#include "resource_traits.h"
#include "screen_point.h"

#include <streambuf>
#include <vector>

class t_progress_handler;

class t_animation_base
{
public:
	// The point of the image that stands on the place where the animation is shown.
	t_screen_point const& get_base_point() const
	{
		return m_base_point;
	}
	int get_frame_count() const
	{
		return m_frame_order.size();
	}
	// In milliseconds.
	int get_frame_delay() const
	{
		return m_frame_delay;
	}
	// The numbers of the layers, sorted by name, in the order in which they are shown.
	std::vector<int> const& get_frame_order() const
	{
		return m_frame_order;
	}
	void set_base_point(t_screen_point const& point)
	{
		m_base_point = point;
	}
	void set_frame_order(std::vector<int> const& order)
	{
		m_frame_order = order;
	}
	void set_frame_delay(int delay)
	{
		m_frame_delay = delay;
	}
	void set_is_valid(bool x_is_valid, bool y_is_valid)
	{
		m_x_is_valid = x_is_valid;
		m_y_is_valid = y_is_valid;
	}
	bool x_is_valid() const
	{
		return m_x_is_valid;
	}
	bool y_is_valid() const
	{
		return m_y_is_valid;
	}

protected:
	t_screen_point   m_base_point;
	int              m_frame_delay;
	std::vector<int> m_frame_order;
	bool             m_x_is_valid;
	bool             m_y_is_valid;
};

// As the files store it.
class t_animation_24 : public t_bitmap_group_24, public t_animation_base
{
public:
	t_animation_24();

	bool read(std::streambuf& stream, t_progress_handler* handler = NULL);
	bool write(std::streambuf& stream) const;
};

template <>
class t_resource_traits<t_animation_24>
{
public:
	static char const prefix[];
	static char const extension[];
};

inline bool read(std::streambuf& stream, t_animation_24& animation)
{
	return animation.read(stream);
}

class t_animation : public t_bitmap_group, public t_animation_base
{
public:
	t_animation()
	{
	}
	t_animation(t_animation_24 const& animation);

	t_bitmap_layer const* get_frame(int frame) const
	{
		return begin()[m_frame_order[frame]].get();
	}
}; // SIZE(t_animation, 0x34)

#endif
