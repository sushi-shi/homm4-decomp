// The picture of an object with an image sequence: what images in one part and in several have in common.
#ifndef SIMPLE_ADV_OBJECT_IMAGE_H
#define SIMPLE_ADV_OBJECT_IMAGE_H

#include "adv_object_image.h"
#include "image_sequence.h"

#include <streambuf>

class t_simple_adv_object_image;

template <class t_base, class t_derived, class t_sequence> class t_simple_adv_object_image_base : public t_base
{
	friend class t_simple_adv_object_image_base<t_adv_object_image, t_simple_adv_object_image, t_image_sequence>;

public:
	t_simple_adv_object_image_base()
	{
	}
	// From an image with other colors. This must stand before the copying constructor, or VC6 takes the two for the same (C2535).
	template <class t_other_base, class t_other_derived, class t_other_sequence>
	t_simple_adv_object_image_base(
		t_simple_adv_object_image_base<t_other_base, t_other_derived, t_other_sequence> const& other)
		: m_sequence(other.m_sequence, t_screen_point(0, 0))
	{
	}
	t_simple_adv_object_image_base(t_simple_adv_object_image_base const& other)
		: m_sequence(other.m_sequence)
	{
	}

	virtual int get_frame_count() const
	{
		return m_sequence.get_frame_count();
	}
	virtual t_screen_point get_offset() const
	{
		return m_sequence.get_offset();
	}
	virtual t_screen_rect get_rect() const
	{
		return m_sequence.get_rect();
	}
	virtual t_screen_rect get_rect(int frame_num) const
	{
		return m_sequence.get_rect(frame_num);
	}
	virtual unsigned short get_sequence_type() const
	{
		return m_sequence.get_sequence_type();
	}
	virtual t_screen_rect get_shadow_rect() const
	{
		return m_sequence.get_shadow_rect();
	}
	virtual t_screen_rect get_shadow_rect(int frame_num) const
	{
		return m_sequence.get_shadow_rect(frame_num);
	}
	virtual bool hit_test(int frame_num, t_screen_point const& point) const
	{
		return m_sequence.hit_test(frame_num, point);
	}
	virtual void toggle_base_frame_draw(bool draw)
	{
		m_sequence.toggle_base_frame_draw(draw);
	}

protected:
	virtual void on_rect_changed(t_screen_rect const& old_rect, t_screen_rect const& new_rect)
	{
	}

	t_sequence m_sequence;
};

class t_simple_adv_object_image_24
	: public t_simple_adv_object_image_base<t_adv_object_image_24, t_simple_adv_object_image_24, t_image_sequence_24>
{
public:
	virtual void get_frames(t_bitmap_group_24& frames) const;
	bool         read(std::streambuf& stream);
	bool         read_version(std::streambuf& stream, int version);
	// Not in the game. Finds out an offset as well.
	bool         set_frames(t_bitmap_group_24 const& frames);
	bool         set_frames(t_bitmap_group_24 const& frames, t_screen_point const& offset);
	bool         write(std::streambuf& stream) const;
};

class t_simple_adv_object_image
	: public t_simple_adv_object_image_base<t_adv_object_image, t_simple_adv_object_image, t_image_sequence>
{
public:
	t_simple_adv_object_image()
	{
	}
	t_simple_adv_object_image(t_simple_adv_object_image_24 const& other)
		: t_simple_adv_object_image_base<t_adv_object_image, t_simple_adv_object_image, t_image_sequence>(other)
	{
	}

	// An opacity of 15 covers what is there.
	virtual void draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	                     t_screen_point const& point, int opacity) const;
	virtual void draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const;
	virtual void draw_shadow_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	                            t_screen_point const& point) const;
	virtual void draw_shadow_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const;
};

#endif
