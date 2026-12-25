#include "precompiled.h"

#include "underlay_adv_object_image.h"

#include "adv_object_image_visitor.h"
#include "streambuf_operators.h"
#include "va.h"

// Retail bug: the opacity is lost, the ground is always drawn as if it were 15.
VA(0x008c9550, 0x21)
void t_underlay_adv_object_subimage::draw_to(int frame_num, t_screen_rect const& rect,
                                             t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
                                             int opacity) const
{
	get_image().draw_to(frame_num, rect, bitmap, point, k_opaque_alpha);
}

VA(0x008c9580, 0x1a)
void t_underlay_adv_object_subimage::draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap,
                                             t_screen_point const& point) const
{
	get_image().draw_to(frame_num, bitmap, point);
}

VA(0x008c95a0, 0x5f)
t_underlay_adv_object_image_24::t_underlay_adv_object_image_24()
	: t_underlay_adv_object_image_base<t_simple_adv_object_image_24, t_underlay_adv_object_image_24,
                                       t_underlay_adv_object_subimage_24>(*this)
{
}

t_underlay_adv_object_image_24::t_underlay_adv_object_image_24(t_underlay_adv_object_image_24 const& other)
	: t_underlay_adv_object_image_base<t_simple_adv_object_image_24, t_underlay_adv_object_image_24,
                                       t_underlay_adv_object_subimage_24>(other, *this)
{
}

t_underlay_adv_object_image_24::t_underlay_adv_object_image_24(t_simple_adv_object_image_24 const& other)
	: t_underlay_adv_object_image_base<t_simple_adv_object_image_24, t_underlay_adv_object_image_24,
                                       t_underlay_adv_object_subimage_24>(other, *this)
{
}

void t_underlay_adv_object_image_24::accept(t_adv_object_image_visitor_24& visitor)
{
	visitor.visit(*this);
}

void t_underlay_adv_object_image_24::accept(t_adv_object_image_visitor_24& visitor) const
{
	visitor.visit(*this);
}

VA(0x008c96e0, 0x8b)
std::auto_ptr<t_adv_object_image_24> t_underlay_adv_object_image_24::clone() const
{
	return std::auto_ptr<t_adv_object_image_24>(new t_underlay_adv_object_image_24(*this));
}

VA(0x008c9770, 0x96)
std::auto_ptr<t_adv_object_image> t_underlay_adv_object_image_24::clone_as_16() const
{
	return std::auto_ptr<t_adv_object_image>(new t_underlay_adv_object_image(*this));
}

VA(0x008c9810, 0xc3)
bool t_underlay_adv_object_image_24::read(std::streambuf& stream)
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

// Before version 1 there is the body of a simple image of version 0.
VA(0x008c98e0, 0x23)
bool t_underlay_adv_object_image_24::read_version(std::streambuf& stream, int version)
{
	if (version < 1)
		return t_simple_adv_object_image_24::read_version(stream, 0);
	return t_simple_adv_object_image_24::read(stream);
}

// Dead in retail (never called): only the editor calls it.
bool t_underlay_adv_object_image_24::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, 1);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return t_simple_adv_object_image_24::write(stream);
}

t_underlay_adv_object_image::t_underlay_adv_object_image()
	: t_underlay_adv_object_image_base<t_simple_adv_object_image, t_underlay_adv_object_image,
                                       t_underlay_adv_object_subimage>(*this)
{
}

t_underlay_adv_object_image::t_underlay_adv_object_image(t_underlay_adv_object_image const& other)
	: t_underlay_adv_object_image_base<t_simple_adv_object_image, t_underlay_adv_object_image,
                                       t_underlay_adv_object_subimage>(other, *this)
{
}

t_underlay_adv_object_image::t_underlay_adv_object_image(t_underlay_adv_object_image_24 const& other)
	: t_underlay_adv_object_image_base<t_simple_adv_object_image, t_underlay_adv_object_image,
                                       t_underlay_adv_object_subimage>(other, *this)
{
}

t_underlay_adv_object_image::t_underlay_adv_object_image(t_simple_adv_object_image const& other)
	: t_underlay_adv_object_image_base<t_simple_adv_object_image, t_underlay_adv_object_image,
                                       t_underlay_adv_object_subimage>(other, *this)
{
}

void t_underlay_adv_object_image::accept(t_adv_object_image_visitor& visitor)
{
	visitor.visit(*this);
}

void t_underlay_adv_object_image::accept(t_adv_object_image_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x008c99a0, 0x8b)
std::auto_ptr<t_adv_object_image> t_underlay_adv_object_image::clone() const
{
	return std::auto_ptr<t_adv_object_image>(new t_underlay_adv_object_image(*this));
}
