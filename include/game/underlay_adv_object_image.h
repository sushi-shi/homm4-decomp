// The picture of an object that lies flat on the ground. It is drawn in one
// part, below everything else.
#ifndef UNDERLAY_ADV_OBJECT_IMAGE_H
#define UNDERLAY_ADV_OBJECT_IMAGE_H

#include "simple_adv_object_image.h"
#include "uncopyable.h"

#include <assert.h>

template <class t_base, class t_image> class t_underlay_adv_object_subimage_base : public t_base
{
public:
	t_underlay_adv_object_subimage_base(t_image const& image)
		: m_image(image)
	{
	}

	virtual int get_depth_offset() const
	{
		return 0;
	}
	t_image const& get_image() const
	{
		return m_image;
	}
	virtual t_screen_rect get_rect() const
	{
		return m_image.get_rect();
	}
	virtual t_screen_rect get_rect(int frame_num) const
	{
		return m_image.get_rect(frame_num);
	}
	virtual bool is_underlay() const
	{
		return true;
	}

private:
	t_image const& m_image;
};

class t_underlay_adv_object_image;
class t_underlay_adv_object_image_24;

class t_underlay_adv_object_subimage_24
	: public t_underlay_adv_object_subimage_base<t_adv_object_subimage_24, t_underlay_adv_object_image_24>
{
public:
	t_underlay_adv_object_subimage_24(t_underlay_adv_object_image_24 const& image)
		: t_underlay_adv_object_subimage_base<t_adv_object_subimage_24, t_underlay_adv_object_image_24>(image)
	{
	}
};

class t_underlay_adv_object_subimage
	: public t_underlay_adv_object_subimage_base<t_adv_object_subimage, t_underlay_adv_object_image>
{
public:
	t_underlay_adv_object_subimage(t_underlay_adv_object_image const& image)
		: t_underlay_adv_object_subimage_base<t_adv_object_subimage, t_underlay_adv_object_image>(image)
	{
	}

	virtual void draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	                     t_screen_point const& point, int opacity) const;
	virtual void draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const;
};

template <class t_base, class t_image, class t_subimage> class t_underlay_adv_object_image_base
	: public t_base, private t_uncopyable
{
public:
	t_underlay_adv_object_image_base(t_image const& image)
		: m_subimage(image)
	{
	}
	// From an image with other colors. Before the copying constructor, as in the base.
	template <class t_other_base, class t_other_image, class t_other_subimage>
	t_underlay_adv_object_image_base(
		t_underlay_adv_object_image_base<t_other_base, t_other_image, t_other_subimage> const& other, t_image const& image)
		: t_base(other), m_subimage(image)
	{
	}
	t_underlay_adv_object_image_base(t_underlay_adv_object_image_base const& other, t_image const& image)
		: t_base(other), m_subimage(image)
	{
	}
	t_underlay_adv_object_image_base(t_base const& other, t_image const& image)
		: t_base(other), m_subimage(image)
	{
	}

	virtual typename t_base::t_abstract_subimage const& get_subimage(int subimage_num) const
	{
		assert(subimage_num == 0);
		return m_subimage;
	}
	virtual int get_subimage_count() const
	{
		return 1;
	}

private:
	t_subimage m_subimage;
};

class t_underlay_adv_object_image_24
	: public t_underlay_adv_object_image_base<t_simple_adv_object_image_24, t_underlay_adv_object_image_24,
                                              t_underlay_adv_object_subimage_24>
{
public:
	t_underlay_adv_object_image_24();
	t_underlay_adv_object_image_24(t_underlay_adv_object_image_24 const& other);
	t_underlay_adv_object_image_24(t_simple_adv_object_image_24 const& other);

	virtual void                                 accept(t_adv_object_image_visitor_24& visitor);
	virtual void                                 accept(t_adv_object_image_visitor_24& visitor) const;
	virtual std::auto_ptr<t_adv_object_image_24> clone() const;
	virtual std::auto_ptr<t_adv_object_image>    clone_as_16() const;
	bool                                         read(std::streambuf& stream);
	bool                                         read_version(std::streambuf& stream, int version);
	bool                                         write(std::streambuf& stream) const;
};

class t_underlay_adv_object_image
	: public t_underlay_adv_object_image_base<t_simple_adv_object_image, t_underlay_adv_object_image,
                                              t_underlay_adv_object_subimage>
{
public:
	t_underlay_adv_object_image();
	t_underlay_adv_object_image(t_underlay_adv_object_image const& other);
	t_underlay_adv_object_image(t_underlay_adv_object_image_24 const& other);
	t_underlay_adv_object_image(t_simple_adv_object_image const& other);

	virtual void                              accept(t_adv_object_image_visitor& visitor);
	virtual void                              accept(t_adv_object_image_visitor& visitor) const;
	virtual std::auto_ptr<t_adv_object_image> clone() const;
};

#endif
