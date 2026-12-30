// The images of one movement: frames and shadows, each of them a layer of a group.
//
// The names of the layers say which frames they belong to: "frame 1 2" is the first and the second
// frame, "shadow 1 2" their shadow. "base_frame" and "base_shadow" are drawn below all frames.
#ifndef IMAGE_SEQUENCE_H
#define IMAGE_SEQUENCE_H

// Evidence: the headers of the library stand in front of those of the game. In copy_backward of
// t_bitmap_layer_24 the program has size() before capacity(), which the compiler does only with so
// many names in front of the class (docs/vc6/regalloc.md).
#include <assert.h>
#include <list>
#include <limits>
#include <streambuf>
#include <string>
#include <vector>

#include "bitmap_group.h"
#include "screen_point.h"
#include "screen_rect.h"

template <class t_pixel> class t_abstract_bitmap;

// The layers of a frame. The greatest number stands for none.
class t_image_sequence_frame_info
{
public:
	t_image_sequence_frame_info()
		: frame(std::numeric_limits<unsigned long>::max()), shadow(std::numeric_limits<unsigned long>::max())
	{
	}

	unsigned long frame;
	unsigned long shadow;
};

// Switches to look at a part of the pictures alone. Nothing sets them.
extern bool g_disable_base_frames_drawing;
extern bool g_disable_base_shadow_drawing;
extern bool g_disable_shadow_drawing;
extern bool g_disable_frames_drwaing;

class t_image_sequence;

// The numbers that the files have for a sequence.
//
// Evidence: the names are ours. get_sequence_type gives an unsigned short, by its
// name in the debug build.
enum t_image_sequence_type
{
	k_sequence_simple = 1,
	k_sequence_with_base // a base frame or a base shadow lies under all frames
};

int const k_no_base_layer = -1; // in place of the number of the base frame or of the base shadow

class t_image_sequence_base_base
{
	friend class t_image_sequence;

public:
	virtual ~t_image_sequence_base_base();

	void delete_frame(int frame_num);
	void delete_shadow(int frame_num);
	void duplicate_frame(int frame_num);
	void duplicate_shadow(int frame_num);
	// Stands for a frame without a layer.
	static unsigned long empty_frame_index()
	{
		return std::numeric_limits<unsigned long>::max();
	}
	// The layer below all frames, or k_no_base_layer.
	short get_base_frame() const
	{
		return m_base_frame;
	}
	short get_base_shadow() const
	{
		return m_base_shadow;
	}
	int get_frame_count() const
	{
		return m_frame_info_vector.size();
	}
	// The layer of a frame.
	unsigned long get_frame_index(int frame_num) const
	{
		assert(frame_num >= 0 && frame_num < m_frame_info_vector.size());
		return m_frame_info_vector[frame_num].frame;
	}
	t_screen_point get_offset() const
	{
		return m_offset;
	}
	// Around all frames.
	t_screen_rect get_rect() const
	{
		return m_frame_extent;
	}
	// Around a frame, together with the base frame.
	t_screen_rect get_rect(int frame_num) const
	{
		unsigned long index = get_frame_index(frame_num);

		if (index == empty_frame_index())
			return t_screen_rect(0, 0, 0, 0);

		t_screen_rect rect = get_layer_base(index).get_rect();

		if (m_sequence_type == k_sequence_simple || m_base_frame == k_no_base_layer)
			return rect + get_offset();
		rect = get_extent(rect, get_layer_base(m_base_frame).get_rect());
		return rect + get_offset();
	}
	unsigned short get_sequence_type() const // a t_image_sequence_type
	{
		return m_sequence_type;
	}
	unsigned long get_shadow_index(int frame_num) const
	{
		assert(frame_num >= 0 && frame_num < m_frame_info_vector.size());
		return m_frame_info_vector[frame_num].shadow;
	}
	// Around all shadows.
	t_screen_rect get_shadow_rect() const
	{
		return m_shadow_extent;
	}
	t_screen_rect get_shadow_rect(int frame_num) const
	{
		unsigned long index = get_shadow_index(frame_num);

		if (index == empty_frame_index())
			return t_screen_rect(0, 0, 0, 0);

		t_screen_rect rect = get_layer_base(index).get_rect();

		if (m_sequence_type == k_sequence_simple || m_base_shadow == k_no_base_layer)
			return rect + get_offset();
		rect = get_extent(rect, get_layer_base(m_base_shadow).get_rect());
		return rect + get_offset();
	}
	// Whether the frame or the base frame has something at that place.
	bool hit_test(int frame_num, t_screen_point const& point) const
	{
		unsigned long index = get_frame_index(frame_num);

		if (m_sequence_type == k_sequence_simple || m_base_frame == k_no_base_layer)
			return index != empty_frame_index() && get_layer_base(index).contains(point - get_offset());
		if (m_sequence_type == k_sequence_with_base)
			return index != empty_frame_index()
			    && (get_layer_base(index).contains(point - get_offset())
			        || get_layer_base(m_base_frame).contains(point - get_offset()));
		return false;
	}
	void move_frame(int from, int to);
	void move_shadow(int from, int to);
	void set_offset(t_screen_point const& offset)
	{
		t_screen_point old_offset = get_offset();

		m_offset = offset;
		m_frame_extent += offset - old_offset;
		m_shadow_extent += offset - old_offset;
	}
	void toggle_base_frame_draw(bool draw)
	{
		m_draw_base_frame = draw;
	}

protected:
	void                                            caluate_frame_rect_lists();
	virtual void                                    delete_layer(unsigned long layer_index) = 0;
	std::vector<t_image_sequence_frame_info> const& get_frame_info_vector() const
	{
		return m_frame_info_vector;
	}
	virtual t_bitmap_layer&       get_layer_base(unsigned long layer_index) = 0;
	virtual t_bitmap_layer const& get_layer_base(unsigned long layer_index) const = 0;
	virtual unsigned long         get_layer_count() const = 0;
	void                          resync_frames();

	std::vector<t_image_sequence_frame_info> m_frame_info_vector;
	std::vector<std::list<t_screen_rect> >   m_frame_rect_lists; // Dead in retail (never read): always empty
	t_screen_point                           m_offset;
	t_screen_rect                            m_frame_extent;
	t_screen_rect                            m_shadow_extent;
	unsigned short                           m_sequence_type;
	short                                    m_base_frame;
	short                                    m_base_shadow;
	bool                                     m_draw_base_frame; // Dead in retail (never read)
};

template <class t_group>
class t_image_sequence_base : public t_image_sequence_base_base
{
public:
	t_image_sequence_base();
	t_image_sequence_base(t_image_sequence_base_base const& sequence, t_group const& frames);

	// NULL for a frame without a layer.
	t_bitmap_layer const* get_frame_ptr(int frame_num) const
	{
		unsigned long index = get_frame_index(frame_num);

		if (index == empty_frame_index())
			return NULL;
		return &m_frames[index];
	}

protected:
	virtual void          delete_layer(unsigned long layer_index);
	t_bitmap_layer const* get_frame_shadow_ptr(int frame_num) const
	{
		unsigned long index = get_shadow_index(frame_num);

		if (index == empty_frame_index())
			return NULL;
		return &m_frames[index];
	}
	virtual t_bitmap_layer&       get_layer_base(unsigned long layer_index);
	virtual t_bitmap_layer const& get_layer_base(unsigned long layer_index) const;
	virtual unsigned long         get_layer_count() const;

	t_group m_frames;
};

template <class t_group>
t_image_sequence_base<t_group>::t_image_sequence_base()
{
	m_sequence_type = k_sequence_simple;
	m_base_frame = k_no_base_layer;
	m_base_shadow = k_no_base_layer;
	m_draw_base_frame = true;
}

template <class t_group>
t_image_sequence_base<t_group>::t_image_sequence_base(t_image_sequence_base_base const& sequence, t_group const& frames)
	: t_image_sequence_base_base(sequence), m_frames(frames)
{
	m_sequence_type = sequence.get_sequence_type();
	m_base_frame = sequence.get_base_frame();
	m_base_shadow = sequence.get_base_shadow();
	m_draw_base_frame = true;
}

template <class t_group>
void t_image_sequence_base<t_group>::delete_layer(unsigned long layer_index)
{
	assert(layer_index >= 0 && layer_index < m_frames.size());
	m_frames.erase(m_frames.begin() + layer_index);
}

template <class t_group>
t_bitmap_layer& t_image_sequence_base<t_group>::get_layer_base(unsigned long layer_index)
{
	assert(layer_index >= 0 && layer_index < m_frames.size());
	return m_frames[layer_index];
}

template <class t_group>
t_bitmap_layer const& t_image_sequence_base<t_group>::get_layer_base(unsigned long layer_index) const
{
	assert(layer_index >= 0 && layer_index < m_frames.size());
	return m_frames[layer_index];
}

template <class t_group>
unsigned long t_image_sequence_base<t_group>::get_layer_count() const
{
	return m_frames.size();
}

// As it stands in the resource files, with colors of 24 bits.
class t_image_sequence_24 : public t_image_sequence_base<t_bitmap_group_24>
{
public:
	t_bitmap_group_24 const& get_frames() const
	{
		return m_frames;
	}
	t_bitmap_group_24& get_frames()
	{
		return m_frames;
	}
	bool read(std::streambuf& stream);
	// Version 1 has a name behind the offset.
	bool read_version(std::streambuf& stream, int version, std::string* name);
	// Finds out from the names of the layers what they are. Fails if there is no
	// frame, or a layer twice.
	bool set_frames(t_bitmap_group_24 const& frames);
	bool write(std::streambuf& stream) const;
}; // SIZE(t_image_sequence_24, 0x64)

// In the colors of the screen.
class t_image_sequence : public t_image_sequence_base<t_bitmap_group>
{
public:
	t_image_sequence()
	{
	}
	// The same frames, cut from the layers of another image.
	t_image_sequence(t_image_sequence_base_base const& sequence, t_bitmap_group const& frames)
		: t_image_sequence_base<t_bitmap_group>(sequence, frames)
	{
	}
	t_image_sequence(t_image_sequence_24 const& sequence, t_screen_point const& offset);
	t_image_sequence(t_image_sequence_24 const& sequence, double scale, t_screen_point const& offset);

	void draw_base_frame_to(t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
	                        int opacity) const
	{
		if (m_sequence_type == k_sequence_simple)
			return;
		if (g_disable_base_frames_drawing == true)
			return;
		if (m_base_frame == k_no_base_layer)
			return;
		assert(m_base_frame < m_frames.size());

		t_bitmap_layer const* layer = &m_frames[m_base_frame];

		if (layer != NULL)
			layer->draw_to(rect, bitmap, point, opacity);
	}
	void draw_base_frame_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point, int opacity) const
	{
		if (m_sequence_type == k_sequence_simple)
			return;
		if (g_disable_base_frames_drawing == true)
			return;
		if (m_base_frame == k_no_base_layer)
			return;
		assert(m_base_frame < m_frames.size());

		t_bitmap_layer const* layer = &m_frames[m_base_frame];

		if (layer != NULL)
			layer->draw_to(bitmap, point, opacity);
	}
	void draw_base_shadow_to(t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
	                        int opacity) const
	{
		if (m_sequence_type == k_sequence_simple)
			return;
		if (g_disable_base_shadow_drawing == true)
			return;
		if (m_base_shadow == k_no_base_layer)
			return;
		assert(m_base_shadow < m_frames.size());

		t_bitmap_layer const* layer = &m_frames[m_base_shadow];

		if (layer != NULL)
			layer->draw_to(rect, bitmap, point, opacity);
	}
	void draw_base_shadow_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point, int opacity) const
	{
		if (m_sequence_type == k_sequence_simple)
			return;
		if (g_disable_base_shadow_drawing == true)
			return;
		if (m_base_shadow == k_no_base_layer)
			return;
		assert(m_base_shadow < m_frames.size());

		t_bitmap_layer const* layer = &m_frames[m_base_shadow];

		if (layer != NULL)
			layer->draw_to(bitmap, point, opacity);
	}
	// The base frame, and the frame on it. The point belongs to the upper left
	// corner of the rectangle.
	void draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	             t_screen_point const& point, int opacity) const
	{
		draw_base_frame_to(rect - get_offset(), bitmap, point + rect.top_left(), opacity);
		if (g_disable_frames_drwaing == true)
			return;

		t_bitmap_layer const* layer = get_frame_ptr(frame_num);

		if (layer != NULL)
			layer->draw_to(rect - get_offset(), bitmap, point + rect.top_left(), opacity);
	}
	void draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point, int opacity) const
	{
		draw_base_frame_to(bitmap, point + get_offset(), opacity);
		if (g_disable_frames_drwaing == true)
			return;

		t_bitmap_layer const* layer = get_frame_ptr(frame_num);

		if (layer != NULL)
			layer->draw_to(bitmap, point + get_offset(), opacity);
	}
	void draw_shadow_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	             t_screen_point const& point, int opacity) const
	{
		draw_base_shadow_to(rect - get_offset(), bitmap, point + rect.top_left(), opacity);
		if (g_disable_shadow_drawing == true)
			return;

		t_bitmap_layer const* layer = get_frame_shadow_ptr(frame_num);

		if (layer != NULL)
			layer->draw_to(rect - get_offset(), bitmap, point + rect.top_left(), opacity);
	}
	void draw_shadow_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point, int opacity) const
	{
		draw_base_shadow_to(bitmap, point + get_offset(), opacity);
		if (g_disable_shadow_drawing == true)
			return;

		t_bitmap_layer const* layer = get_frame_shadow_ptr(frame_num);

		if (layer != NULL)
			layer->draw_to(bitmap, point + get_offset(), opacity);
	}
}; // SIZE(t_image_sequence, 0x68)

#endif
