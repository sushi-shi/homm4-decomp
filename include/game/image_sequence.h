// The images of one movement: frames and shadows, each of them a layer of a group.
//
// The names of the layers say which frames they belong to: "frame 1 2" is the first and the second frame,
// "shadow 1 2" their shadow. "base_frame" and "base_shadow" are drawn below all frames.
#ifndef IMAGE_SEQUENCE_H
#define IMAGE_SEQUENCE_H

// These stand first. In copy_backward of t_bitmap_layer_24, the compiler evaluates size() before capacity() only if
// at least 1452 more symbols come before them than with the headers of the game in front (docs/vc6/registers.md).
#include <assert.h>
#include <list>
#include <limits>
#include <streambuf>
#include <string>
#include <vector>

#include "bitmap_group.h"
#include "bitmap_group_24.h"
#include "screen_point.h"
#include "screen_rect.h"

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

class t_image_sequence;

class t_image_sequence_base_base
{
	friend class t_image_sequence;

public:
	virtual ~t_image_sequence_base_base();

	void delete_frame(int frame_num);
	void delete_shadow(int frame_num);
	void duplicate_frame(int frame_num);
	void duplicate_shadow(int frame_num);
	// The layer below all frames, or -1.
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
		return m_frame_info.size();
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
	// 1, or 2 with a base frame or a base shadow.
	unsigned short get_sequence_type() const
	{
		return m_sequence_type;
	}
	// Around all shadows.
	t_screen_rect get_shadow_rect() const
	{
		return m_shadow_extent;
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
		return m_frame_info;
	}
	virtual t_bitmap_layer const& get_layer_base(unsigned long layer_index) const = 0;
	virtual t_bitmap_layer&       get_layer_base(unsigned long layer_index) = 0;
	virtual unsigned long         get_layer_count() const = 0;
	void                          resync_frames();

	std::vector<t_image_sequence_frame_info> m_frame_info;
	std::vector<std::list<t_screen_rect> >   m_frame_rect_lists; // always empty
	t_screen_point                           m_offset;
	t_screen_rect                            m_frame_extent;
	t_screen_rect                            m_shadow_extent;
	unsigned short                           m_sequence_type;
	short                                    m_base_frame;
	short                                    m_base_shadow;
	bool                                     m_draw_base_frame;
};

template <class t_group>
class t_image_sequence_base : public t_image_sequence_base_base
{
public:
	t_image_sequence_base()
	{
		m_sequence_type = 1;
		m_base_frame = -1;
		m_base_shadow = -1;
		m_draw_base_frame = true;
	}

protected:
	virtual void delete_layer(unsigned long layer_index)
	{
		assert(layer_index >= 0 && layer_index < m_frames.size());
		m_frames.erase(m_frames.begin() + layer_index);
	}
	virtual t_bitmap_layer const& get_layer_base(unsigned long layer_index) const
	{
		assert(layer_index >= 0 && layer_index < m_frames.size());
		return m_frames[layer_index];
	}
	virtual t_bitmap_layer& get_layer_base(unsigned long layer_index)
	{
		assert(layer_index >= 0 && layer_index < m_frames.size());
		return m_frames[layer_index];
	}
	virtual unsigned long get_layer_count() const
	{
		return m_frames.size();
	}

	t_group m_frames;
};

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
	// Finds out from the names of the layers what they are. Fails if there is no frame, or a layer twice.
	bool set_frames(t_bitmap_group_24 const& frames);
	bool write(std::streambuf& stream) const;
};

// In the colors of the screen.
class t_image_sequence : public t_image_sequence_base<t_bitmap_group>
{
public:
	t_image_sequence()
	{
	}
	t_image_sequence(t_image_sequence_24 const& sequence, t_screen_point const& offset);
	t_image_sequence(t_image_sequence_24 const& sequence, double scale, t_screen_point const& offset);
};

#endif
