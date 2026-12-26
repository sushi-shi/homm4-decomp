// The picture of an object that stands on the ground. It is cut into columns as wide as half
// a tile. Each has a depth of its own, so that an actor can stand in front of one end of a
// wall and behind the other.
//
// Evidence: the debug build counts k_tile_size before what simple_adv_object_image.h reads.
#ifndef OVERLAY_ADV_OBJECT_IMAGE_H
#define OVERLAY_ADV_OBJECT_IMAGE_H

#include "screen_rect.h"
#include "tile_size.h"
#include "uncopyable.h"

#include "simple_adv_object_image.h"

#include <assert.h>
#include <deque>
#include <streambuf>
#include <vector>

// The depths of the columns.
class t_overlay_adv_object_image_base_base
{
public:
	t_overlay_adv_object_image_base_base()
	{
	}
	t_overlay_adv_object_image_base_base(t_screen_rect const& rect);
	virtual ~t_overlay_adv_object_image_base_base()
	{
	}

	int           get_column_depth_offset(int column) const;
	t_screen_rect get_column_rect(int column) const;
	int           get_left_column() const
	{
		return get_left_col(get_image_rect().left);
	}
	int get_right_column() const
	{
		return get_right_col(get_image_rect().right);
	}
	void set_column_depth_offset(int column, int depth_offset);

protected:
	static int get_left_col(int x);  // the column in which a left edge lies
	static int get_right_col(int x); // the column behind the one in which a right edge lies
	void on_rect_changed(t_screen_rect const& old_rect, t_screen_rect const& new_rect);
	bool read_version(std::streambuf& stream, int version, t_screen_rect const& old_rect);
	bool write(std::streambuf& stream) const;

	enum
	{
		k_column_width = 32
	};

private:
	virtual t_screen_rect get_image_rect() const = 0;

	std::deque<int> m_column_depth_offsets;
};

inline int t_overlay_adv_object_image_base_base::get_left_col(int x)
{
	if (x >= 0)
		return x / k_column_width;
	return (x - (k_column_width - 1)) / k_column_width;
}

inline int t_overlay_adv_object_image_base_base::get_right_col(int x)
{
	if (x >= 0)
		return (x + (k_column_width - 1)) / k_column_width;
	return x / k_column_width;
}

template <class t_base, class t_image> class t_overlay_adv_object_subimage_base : public t_base
{
public:
	t_overlay_adv_object_subimage_base(t_image const& image, int column);

	int                   get_column() const;
	virtual int           get_depth_offset() const;
	t_image const&        get_image() const;
	virtual t_screen_rect get_rect() const;
	virtual t_screen_rect get_rect(int frame_num) const;
	virtual bool          is_underlay() const;

private:
	t_image const* m_image;
	int            m_column;
};

template <class t_base, class t_image>
t_overlay_adv_object_subimage_base<t_base, t_image>::t_overlay_adv_object_subimage_base(t_image const& image, int column)
	: m_image(&image), m_column(column)
{
}

template <class t_base, class t_image>
int t_overlay_adv_object_subimage_base<t_base, t_image>::get_column() const
{
	return m_column;
}

template <class t_base, class t_image>
int t_overlay_adv_object_subimage_base<t_base, t_image>::get_depth_offset() const
{
	return m_image->get_column_depth_offset(m_column);
}

template <class t_base, class t_image>
t_image const& t_overlay_adv_object_subimage_base<t_base, t_image>::get_image() const
{
	return *m_image;
}

template <class t_base, class t_image>
t_screen_rect t_overlay_adv_object_subimage_base<t_base, t_image>::get_rect() const
{
	return m_image->get_column_rect(m_column);
}

template <class t_base, class t_image>
t_screen_rect t_overlay_adv_object_subimage_base<t_base, t_image>::get_rect(int frame_num) const
{
	return m_image->get_column_rect(m_column);
}

template <class t_base, class t_image>
bool t_overlay_adv_object_subimage_base<t_base, t_image>::is_underlay() const
{
	return false;
}

// Evidence: the type information follows the order in which classes are first named. In all of
// seven editions the 24-bit image comes shortly before the other one.
class t_overlay_adv_object_image_24;
class t_overlay_adv_object_image;

class t_overlay_adv_object_subimage_24
	: public t_overlay_adv_object_subimage_base<t_adv_object_subimage_24, t_overlay_adv_object_image_24>
{
public:
	t_overlay_adv_object_subimage_24(t_overlay_adv_object_image_24 const& image, int column)
		: t_overlay_adv_object_subimage_base<t_adv_object_subimage_24, t_overlay_adv_object_image_24>(image, column)
	{
	}
}; // SIZE(t_overlay_adv_object_subimage_24, 0xc)

class t_overlay_adv_object_subimage
	: public t_overlay_adv_object_subimage_base<t_adv_object_subimage, t_overlay_adv_object_image>
{
public:
	t_overlay_adv_object_subimage(t_overlay_adv_object_image const& image, int column)
		: t_overlay_adv_object_subimage_base<t_adv_object_subimage, t_overlay_adv_object_image>(image, column)
	{
	}

	virtual void draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	                     t_screen_point const& point, int opacity) const;
	virtual void draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const;
}; // SIZE(t_overlay_adv_object_subimage, 0xc)

template <class t_base, class t_image, class t_subimage> class t_overlay_adv_object_image_base
	: public t_base, public t_overlay_adv_object_image_base_base, private t_uncopyable
{
	friend class t_overlay_adv_object_image_base<t_simple_adv_object_image, t_overlay_adv_object_image,
	                                             t_overlay_adv_object_subimage>;

public:
	// This compiler takes no type of the base in the result of a function that is
	// defined outside of the class.
	typedef typename t_base::t_abstract_subimage t_abstract_subimage;

	t_overlay_adv_object_image_base(t_image const& image);
	// From an image with other colors. Before the copying constructor, as in the base.
	template <class t_other_base, class t_other_image, class t_other_subimage>
	t_overlay_adv_object_image_base(
		t_overlay_adv_object_image_base<t_other_base, t_other_image, t_other_subimage> const& other, t_image const& image)
		: t_base(other), t_overlay_adv_object_image_base_base(other), m_image(image)
	{
		build_subimage_vector(get_left_column(), get_right_column());
	}
	t_overlay_adv_object_image_base(t_overlay_adv_object_image_base const& other, t_image const& image);
	t_overlay_adv_object_image_base(t_base const& other, t_image const& image);

	virtual t_abstract_subimage const& get_subimage(int subimage_num) const;
	virtual int                        get_subimage_count() const;

protected:
	virtual void on_rect_changed(t_screen_rect const& old_rect, t_screen_rect const& new_rect);

private:
	void                  build_subimage_vector(int left_column, int right_column);
	virtual t_screen_rect get_image_rect() const;

	t_image const&          m_image;
	std::vector<t_subimage> m_subimage_vector;
};

template <class t_base, class t_image, class t_subimage>
t_overlay_adv_object_image_base<t_base, t_image, t_subimage>::t_overlay_adv_object_image_base(t_image const& image)
	: m_image(image)
{
}

template <class t_base, class t_image, class t_subimage>
t_overlay_adv_object_image_base<t_base, t_image, t_subimage>::t_overlay_adv_object_image_base(
	t_overlay_adv_object_image_base const& other, t_image const& image)
	: t_base(other), t_overlay_adv_object_image_base_base(other), m_image(image)
{
	std::vector<t_subimage>::const_iterator subimage;

	m_subimage_vector.reserve(other.m_subimage_vector.size());
	for (subimage = other.m_subimage_vector.begin(); subimage != other.m_subimage_vector.end(); subimage++)
		m_subimage_vector.push_back(t_subimage(m_image, subimage->get_column()));
}

template <class t_base, class t_image, class t_subimage>
t_overlay_adv_object_image_base<t_base, t_image, t_subimage>::t_overlay_adv_object_image_base(
	t_base const& other, t_image const& image)
	: t_base(other), t_overlay_adv_object_image_base_base(other.get_rect()), m_image(image)
{
	build_subimage_vector(get_left_column(), get_right_column());
}

template <class t_base, class t_image, class t_subimage>
typename t_overlay_adv_object_image_base<t_base, t_image, t_subimage>::t_abstract_subimage const&
t_overlay_adv_object_image_base<t_base, t_image, t_subimage>::get_subimage(int subimage_num) const
{
	assert(subimage_num >= 0 && subimage_num < m_subimage_vector.size());
	return m_subimage_vector[subimage_num];
}

template <class t_base, class t_image, class t_subimage>
int t_overlay_adv_object_image_base<t_base, t_image, t_subimage>::get_subimage_count() const
{
	return m_subimage_vector.size();
}

template <class t_base, class t_image, class t_subimage>
void t_overlay_adv_object_image_base<t_base, t_image, t_subimage>::on_rect_changed(t_screen_rect const& old_rect,
                                                                                    t_screen_rect const& new_rect)
{
	int left;
	int right;

	t_overlay_adv_object_image_base_base::on_rect_changed(old_rect, new_rect);
	left = get_left_col(new_rect.left);
	right = get_right_col(new_rect.right);
	if (left != get_left_col(old_rect.left) || right != get_right_col(old_rect.right))
		build_subimage_vector(left, right);
}

template <class t_base, class t_image, class t_subimage>
void t_overlay_adv_object_image_base<t_base, t_image, t_subimage>::build_subimage_vector(int left_column, int right_column)
{
	std::vector<t_subimage> subimages;

	subimages.reserve(right_column - left_column);
	for (int column = left_column; column != right_column; column++)
		subimages.push_back(t_subimage(m_image, column));
	m_subimage_vector.swap(subimages);
}

template <class t_base, class t_image, class t_subimage>
t_screen_rect t_overlay_adv_object_image_base<t_base, t_image, t_subimage>::get_image_rect() const
{
	return get_rect();
}

class t_overlay_adv_object_image_24
	: public t_overlay_adv_object_image_base<t_simple_adv_object_image_24, t_overlay_adv_object_image_24,
                                             t_overlay_adv_object_subimage_24>
{
public:
	t_overlay_adv_object_image_24();
	t_overlay_adv_object_image_24(t_overlay_adv_object_image_24 const& other);
	t_overlay_adv_object_image_24(t_simple_adv_object_image_24 const& other);

	virtual void                                 accept(t_adv_object_image_visitor_24& visitor);
	virtual void                                 accept(t_adv_object_image_visitor_24& visitor) const;
	virtual std::auto_ptr<t_adv_object_image_24> clone() const;
	virtual std::auto_ptr<t_adv_object_image>    clone_as_16() const;
	bool                                         read(std::streambuf& stream);
	bool                                         read_version(std::streambuf& stream, int version);
	bool                                         write(std::streambuf& stream) const;
}; // SIZE(t_overlay_adv_object_image_24, 0xb4)

class t_overlay_adv_object_image
	: public t_overlay_adv_object_image_base<t_simple_adv_object_image, t_overlay_adv_object_image,
                                             t_overlay_adv_object_subimage>
{
public:
	t_overlay_adv_object_image();
	t_overlay_adv_object_image(t_overlay_adv_object_image const& other);
	t_overlay_adv_object_image(t_overlay_adv_object_image_24 const& other);
	t_overlay_adv_object_image(t_simple_adv_object_image const& other);

	virtual void                              accept(t_adv_object_image_visitor& visitor);
	virtual void                              accept(t_adv_object_image_visitor& visitor) const;
	virtual std::auto_ptr<t_adv_object_image> clone() const;
	void                                      draw_column_to(int column, int frame_num, t_screen_rect const& rect,
	                                                         t_abstract_bitmap<unsigned short>& bitmap,
	                                                         t_screen_point const& point, int opacity) const;
	void                                      draw_column_to(int column, int frame_num, t_abstract_bitmap<unsigned short>& bitmap,
	                                                         t_screen_point const& point) const;
}; // SIZE(t_overlay_adv_object_image, 0xb8)

#endif
