// The picture of an object that lies flat on the ground. It is drawn in one
// part, below everything else.
#ifndef UNDERLAY_ADV_OBJECT_IMAGE_H
#define UNDERLAY_ADV_OBJECT_IMAGE_H

// Evidence for the visitor here: in seven editions the type information stands as if
// t_underlay_adv_object_image and its 24-bit version were named before their subimages. The
// visitor names both. That it is included here is chosen, not proven: a declaration of both would
// do.
#include "adv_object_image_visitor.h"
#include "simple_adv_object_image.h"
#include "uncopyable.h"

#include <assert.h>

template <class t_base, class t_image> class t_underlay_adv_object_subimage_base : public t_base
{
public:
	t_underlay_adv_object_subimage_base(t_image const& image);

	virtual int           get_depth_offset() const;
	t_image const&        get_image() const;
	virtual t_screen_rect get_rect() const;
	virtual t_screen_rect get_rect(int frame_num) const;
	virtual bool          is_underlay() const;

private:
	t_image const& m_image;
};

template <class t_base, class t_image>
t_underlay_adv_object_subimage_base<t_base, t_image>::t_underlay_adv_object_subimage_base(t_image const& image)
	: m_image(image)
{
}

template <class t_base, class t_image>
int t_underlay_adv_object_subimage_base<t_base, t_image>::get_depth_offset() const
{
	return 0;
}

template <class t_base, class t_image>
t_image const& t_underlay_adv_object_subimage_base<t_base, t_image>::get_image() const
{
	return m_image;
}

template <class t_base, class t_image>
t_screen_rect t_underlay_adv_object_subimage_base<t_base, t_image>::get_rect() const
{
	return m_image.get_rect();
}

template <class t_base, class t_image>
t_screen_rect t_underlay_adv_object_subimage_base<t_base, t_image>::get_rect(int frame_num) const
{
	return m_image.get_rect(frame_num);
}

template <class t_base, class t_image>
bool t_underlay_adv_object_subimage_base<t_base, t_image>::is_underlay() const
{
	return true;
}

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
	// This compiler takes no type of the base in the result of a function that is
	// defined outside of the class.
	typedef typename t_base::t_abstract_subimage t_abstract_subimage;

	t_underlay_adv_object_image_base(t_image const& image);
	// From an image with other colors. Before the copying constructor, as in the base.
	template <class t_other_base, class t_other_image, class t_other_subimage>
	t_underlay_adv_object_image_base(
		t_underlay_adv_object_image_base<t_other_base, t_other_image, t_other_subimage> const& other, t_image const& image)
		: t_base(other), m_subimage(image)
	{
	}
	t_underlay_adv_object_image_base(t_underlay_adv_object_image_base const& other, t_image const& image);
	t_underlay_adv_object_image_base(t_base const& other, t_image const& image);

	virtual t_abstract_subimage const& get_subimage(int subimage_num) const;
	virtual int                        get_subimage_count() const;

private:
	t_subimage m_subimage;
};

template <class t_base, class t_image, class t_subimage>
t_underlay_adv_object_image_base<t_base, t_image, t_subimage>::t_underlay_adv_object_image_base(t_image const& image)
	: m_subimage(image)
{
}

template <class t_base, class t_image, class t_subimage>
t_underlay_adv_object_image_base<t_base, t_image, t_subimage>::t_underlay_adv_object_image_base(
	t_underlay_adv_object_image_base const& other, t_image const& image)
	: t_base(other), m_subimage(image)
{
}

template <class t_base, class t_image, class t_subimage>
t_underlay_adv_object_image_base<t_base, t_image, t_subimage>::t_underlay_adv_object_image_base(
	t_base const& other, t_image const& image)
	: t_base(other), m_subimage(image)
{
}

template <class t_base, class t_image, class t_subimage>
typename t_underlay_adv_object_image_base<t_base, t_image, t_subimage>::t_abstract_subimage const&
t_underlay_adv_object_image_base<t_base, t_image, t_subimage>::get_subimage(int subimage_num) const
{
	assert(subimage_num == 0);
	return m_subimage;
}

template <class t_base, class t_image, class t_subimage>
int t_underlay_adv_object_image_base<t_base, t_image, t_subimage>::get_subimage_count() const
{
	return 1;
}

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
}; // SIZE(t_underlay_adv_object_image_24, 0x74)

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
}; // SIZE(t_underlay_adv_object_image, 0x78)

#endif
