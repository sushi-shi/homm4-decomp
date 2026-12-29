#include "precompiled.h"

#include "animation.h"

#include "resource_traits.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version_with_base_point = 2;
	int const k_version = k_version_with_base_point;
	int const k_greatest_version = 10; // a greater number is the delay of a file without a version
}

DATA_AT(0x0097aa50)
char const t_resource_traits<t_animation_24>::prefix[] = "animation";
DATA_AT(0x0097aa5c)
char const t_resource_traits<t_animation_24>::extension[] = "psd";

VA(0x0051f4a0, 0x3f)
t_animation_24::t_animation_24()
{
	m_frame_delay = 100;
	m_x_is_valid = false;
	m_y_is_valid = false;
	m_base_point.x = 0;
	m_base_point.y = 0;
}

// The first files have no version, but the delay in its place, and end behind it.
// Retail bug: the delay of such a file is lost, it becomes 0.
VA(0x0051f4e0, 0x379)
bool t_animation_24::read(std::streambuf& stream, t_progress_handler* handler)
{
	if (!t_bitmap_group_24::read(stream, handler))
		return false;

	int version = get<unsigned short>(stream);

	if (version > k_greatest_version)
	{
		version = 0;
		m_frame_delay = version;
		m_frame_order.resize(size());
		for (int i = 0; i < size(); i++)
			m_frame_order[i] = i;
	}
	else
	{
		m_frame_delay = get<unsigned short>(stream);

		int count = get<int>(stream);

		if (count == 0)
		{
			m_frame_order.resize(size());
			for (int i = 0; i < size(); i++)
				m_frame_order[i] = i;
		}
		else
		{
			m_frame_order.resize(count);
			::read(stream, m_frame_order.begin(), count * sizeof(int));
		}
	}
	if (version < k_version_with_base_point)
	{
		m_x_is_valid = false;
		m_y_is_valid = false;
		m_base_point.x = 0;
		m_base_point.y = 0;
	}
	else
	{
		m_x_is_valid = get<bool>(stream);
		m_y_is_valid = get<bool>(stream);
		m_base_point = get<t_screen_point>(stream);
	}
	return true;
}

// Dead in retail (never called).
bool t_animation_24::write(std::streambuf& stream) const
{
	if (!t_bitmap_group_24::write(stream))
		return false;
	put<unsigned short>(stream, k_version);
	put<unsigned short>(stream, m_frame_delay);
	put<int>(stream, m_frame_order.size());
	::write(stream, m_frame_order.begin(), m_frame_order.size() * sizeof(int));
	put(stream, m_x_is_valid);
	put(stream, m_y_is_valid);
	put(stream, m_base_point);
	return true;
}

VA(0x0051f860, 0xcb)
t_animation::t_animation(t_animation_24 const& animation)
	: t_bitmap_group(animation), t_animation_base(animation)
{
}
