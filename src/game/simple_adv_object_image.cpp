#include "precompiled.h"

#include "simple_adv_object_image.h"

#include "streambuf_operators.h"
#include "va.h"

VA(0x00844260, 0x1f2)
void t_simple_adv_object_image_24::get_frames(t_bitmap_group_24& frames) const
{
	frames = m_sequence.get_frames();
}

// Dead in retail (never called). The offset moves the top left corner of the frames to (0, 0).
//
// Evidence: size and all 12 calls are those of the debug build, and the calls between setting the
// frames and the offset lie as in this expression.
// Chosen for the match, not proven: which corner; the other three and the size fit as well.
bool t_simple_adv_object_image_24::set_frames(t_bitmap_group_24 const& frames)
{
	t_screen_rect old_rect = m_sequence.get_rect();

	if (!m_sequence.set_frames(frames))
		return false;
	m_sequence.set_offset(-(m_sequence.get_rect() - m_sequence.get_offset()).top_left());

	t_screen_rect new_rect = m_sequence.get_rect();

	if (new_rect != old_rect)
		on_rect_changed(old_rect, new_rect);
	return true;
}

// Dead in retail (never called).
bool t_simple_adv_object_image_24::set_frames(t_bitmap_group_24 const& frames, t_screen_point const& offset)
{
	t_screen_rect old_rect = m_sequence.get_rect();

	if (!m_sequence.set_frames(frames))
		return false;
	m_sequence.set_offset(offset);

	t_screen_rect new_rect = m_sequence.get_rect();

	if (new_rect != old_rect)
		on_rect_changed(old_rect, new_rect);
	return true;
}

VA(0x00844460, 0x114)
bool t_simple_adv_object_image_24::read(std::streambuf& stream)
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
	return read_version(stream, version);
}

// Before version 1 there is the body of an image sequence of version 0.
VA(0x00844580, 0xae)
bool t_simple_adv_object_image_24::read_version(std::streambuf& stream, int version)
{
	t_screen_rect old_rect = m_sequence.get_rect();
	bool          result;

	if (version >= 1)
		result = m_sequence.read(stream);
	else
		result = m_sequence.read_version(stream, 0, 0);
	if (!result)
		return false;

	t_screen_rect new_rect = m_sequence.get_rect();

	if (new_rect != old_rect)
		on_rect_changed(old_rect, new_rect);
	return true;
}

// Dead in retail (never called).
bool t_simple_adv_object_image_24::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, 1);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return m_sequence.write(stream);
}

VA(0x00844630, 0x197)
void t_simple_adv_object_image::draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
                                        t_screen_point const& point, int opacity) const
{
	m_sequence.draw_to(frame_num, rect, bitmap, point, opacity);
}

VA(0x008447d0, 0x115)
void t_simple_adv_object_image::draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap,
                                        t_screen_point const& point) const
{
	m_sequence.draw_to(frame_num, bitmap, point, k_opaque_alpha);
}

VA(0x008448f0, 0x143)
void t_simple_adv_object_image::draw_shadow_to(int frame_num, t_screen_rect const& rect,
                                               t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const
{
	m_sequence.draw_shadow_to(frame_num, rect, bitmap, point, k_opaque_alpha);
}

VA(0x00844a40, 0x116)
void t_simple_adv_object_image::draw_shadow_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap,
                                               t_screen_point const& point) const
{
	m_sequence.draw_shadow_to(frame_num, bitmap, point, k_opaque_alpha);
}
