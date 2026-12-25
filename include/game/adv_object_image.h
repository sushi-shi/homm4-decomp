// The picture of an object on the adventure map. It is drawn in parts, so that what stands behind
// and in front of an object of several cells comes out right.
#ifndef ADV_OBJECT_IMAGE_H
#define ADV_OBJECT_IMAGE_H

#include "screen_point.h"
#include "screen_rect.h"

#include <memory>

template <class t_pixel> class t_abstract_bitmap;
class t_bitmap_group_24;

// A part that is drawn at once.
class t_adv_object_subimage_base
{
public:
	virtual ~t_adv_object_subimage_base()
	{
	}

	virtual int           get_depth_offset() const = 0;
	virtual t_screen_rect get_rect() const = 0;
	virtual t_screen_rect get_rect(int frame_num) const = 0;
	// Whether it lies flat on the ground, below everything else.
	virtual bool          is_underlay() const = 0;
};

class t_adv_object_subimage_24 : public t_adv_object_subimage_base
{
};

class t_adv_object_subimage : public t_adv_object_subimage_base
{
public:
	virtual void draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	                     t_screen_point const& point, int opacity) const = 0;
	virtual void draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const = 0;
}; // SIZE(t_adv_object_subimage, 0x4)

template <class t_image, class t_subimage, class t_visitor> class t_adv_object_image_base
{
public:
	typedef t_subimage t_abstract_subimage;

	virtual ~t_adv_object_image_base();

	virtual void                   accept(t_visitor& visitor) = 0;
	virtual void                   accept(t_visitor& visitor) const = 0;
	virtual std::auto_ptr<t_image> clone() const = 0;
	virtual int                    get_frame_count() const = 0;
	virtual t_screen_point         get_offset() const = 0;
	virtual t_screen_rect          get_rect() const = 0;
	virtual t_screen_rect          get_rect(int frame_num) const = 0;
	virtual unsigned short         get_sequence_type() const = 0;
	virtual t_screen_rect          get_shadow_rect() const = 0;
	virtual t_screen_rect          get_shadow_rect(int frame_num) const = 0;
	virtual t_subimage const&      get_subimage(int subimage_num) const = 0;
	virtual int                    get_subimage_count() const = 0;
	virtual bool                   hit_test(int frame_num, t_screen_point const& point) const = 0;
	virtual void                   toggle_base_frame_draw(bool draw) = 0;
};

template <class t_image, class t_subimage, class t_visitor>
t_adv_object_image_base<t_image, t_subimage, t_visitor>::~t_adv_object_image_base()
{
}

class t_adv_object_image;
class t_adv_object_image_visitor_24;
class t_adv_object_image_visitor;

// As it stands in the resource files, with colors of 24 bits.
class t_adv_object_image_24
	: public t_adv_object_image_base<t_adv_object_image_24, t_adv_object_subimage_24, t_adv_object_image_visitor_24>
{
public:
	virtual void                              get_frames(t_bitmap_group_24& frames) const = 0;
	virtual std::auto_ptr<t_adv_object_image> clone_as_16() const = 0;
};

// In the colors of the screen.
class t_adv_object_image
	: public t_adv_object_image_base<t_adv_object_image, t_adv_object_subimage, t_adv_object_image_visitor>
{
public:
	virtual void draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	                     t_screen_point const& point, int opacity) const = 0;
	virtual void draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const = 0;
	virtual void draw_shadow_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	                            t_screen_point const& point) const = 0;
	virtual void draw_shadow_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const = 0;
};

#endif
