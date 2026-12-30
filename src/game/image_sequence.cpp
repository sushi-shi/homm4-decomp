#include "precompiled.h"

#include "image_sequence.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "format_string.h"
#include "scale_bitmap.h"
#include "screen_point.h"
#include "streambuf_operators.h"

DATA_AT(0x00abdca0)
bool g_disable_base_frames_drawing = false;
DATA_AT(0x00abdca1)
bool g_disable_base_shadow_drawing = false;
DATA_AT(0x00abdca2)
bool g_disable_shadow_drawing = false;
DATA_AT(0x00abdca3)
bool g_disable_frames_drwaing = false;

namespace
{
int const k_version_with_sequence_type = 3; // and with the numbers of the base frame and its shadow
int const k_version = k_version_with_sequence_type;

enum t_layer_type
{
	k_layer_none = -1,
	k_layer_frame,
	k_layer_shadow
};

// What the name of a layer says.
struct t_layer_info
{
	t_layer_info()
		: type(k_layer_none)
	{
	}

	t_layer_type     type;
	std::vector<int> frames;
};

// The numbers of the frames begin with 1 in the name. What is not a number, or
// less, counts for nothing.
VA(0x00748fc0, 0x1f2)
bool parse_layer_name(char const* name, t_layer_info& info)
{
	std::vector<int> frames;
	t_layer_type     type;

	if (memicmp(name, "frame ", 6) == 0)
	{
		type = k_layer_frame;
		name += 6;
	}
	else if (memicmp(name, "shadow ", 7) == 0)
	{
		type = k_layer_shadow;
		name += 7;
	}
	else
		return false;

	std::string buffer;

	while (*name != 0)
	{
		while (isspace(*name))
			name++;
		if (*name == 0)
			break;
		buffer.resize(0);
		while (!isspace(*name) && *name != 0)
		{
			buffer += *name;
			name++;
		}

		int frame = atoi(buffer.c_str());

		if (frame >= 1)
			frames.push_back(frame - 1);
	}
	if (frames.empty())
		return false;
	info.type = type;
	info.frames.swap(frames);
	return true;
}

// The name of a layer, as parse_layer_name reads it.
//
// Dead in retail (never called): only resync_frames uses it.
//
// Evidence: size and calls are those of the debug build, and the Mac version still has "frame",
// "shadow" and " %03i". Only the line number of the second assert is one byte there and four in the
// debug build, so it stood behind line 127.
std::string build_layer_name(t_layer_info const& info)
{
	assert(info.type == k_layer_frame || info.type == k_layer_shadow);
	assert(!info.frames.empty());

	std::string                      result = info.type == k_layer_frame ? "frame" : "shadow";
	std::vector<int>::const_iterator frame = info.frames.begin();
	std::vector<int>::const_iterator end = info.frames.end();

	for (; frame != end; frame++)
		result += format_string(" %03i", *frame + 1);
	return result;
}

void copy_frame_info_vector(std::vector<t_image_sequence_frame_info> const& source,
                            std::vector<t_image_sequence_frame_info>&       dest)
{
	std::vector<t_image_sequence_frame_info>                 result(source.size());
	std::vector<t_image_sequence_frame_info>::const_iterator old_info;
	std::vector<t_image_sequence_frame_info>::iterator       new_info;

	for (old_info = source.begin(), new_info = result.begin(); old_info != source.end(); old_info++, new_info++)
	{
		new_info->frame = old_info->frame;
		new_info->shadow = old_info->shadow;
	}
	result.swap(dest);
}

// Moves a group as long as it exists.
class t_bitmap_group_offsetter
{
public:
	t_bitmap_group_offsetter(t_bitmap_group_24& group, t_screen_point const& offset);
	~t_bitmap_group_offsetter();

private:
	t_bitmap_group_24& m_group;
	t_screen_point     m_offset;
};

t_bitmap_group_offsetter::t_bitmap_group_offsetter(t_bitmap_group_24& group, t_screen_point const& offset)
	: m_group(group), m_offset(offset)
{
	m_group.offset(m_offset);
}

VA(0x007491c0, 0x14)
t_bitmap_group_offsetter::~t_bitmap_group_offsetter()
{
	m_group.offset(-m_offset);
}

// The rectangles around all frames and around all shadows. Those without size do not count, and
// neither does a frame without layer.
template <class t_group>
void compute_extents(t_group const& group, std::vector<t_image_sequence_frame_info> const& frame_info,
                     t_screen_rect& frame_extent, t_screen_rect& shadow_extent)
{
	static unsigned long const                               k_invalid_index = std::numeric_limits<unsigned long>::max();
	std::vector<t_image_sequence_frame_info>::const_iterator info;
	unsigned long                                            index;
	t_screen_rect                                            frame_rect(0, 0, 0, 0);

	for (info = frame_info.begin(); info != frame_info.end(); info++)
	{
		index = info->frame;
		if (index != k_invalid_index)
		{
			if (group[index].get_rect().width() == 0 && group[index].get_rect().height() == 0)
				continue;
			frame_rect = group[index].get_rect();
			for (info++; info != frame_info.end(); info++)
			{
				index = info->frame;
				if (index != k_invalid_index && group[index].get_rect().width() != 0
				    && group[index].get_rect().height() != 0)
					frame_rect = get_extent(frame_rect, group[index].get_rect());
			}
			break;
		}
	}

	t_screen_rect shadow_rect(0, 0, 0, 0);

	for (info = frame_info.begin(); info != frame_info.end(); info++)
	{
		index = info->shadow;
		if (index != k_invalid_index)
		{
			if (group[index].get_rect().width() == 0 && group[index].get_rect().height() == 0)
				continue;
			shadow_rect = group[index].get_rect();
			for (info++; info != frame_info.end(); info++)
			{
				index = info->shadow;
				if (index != k_invalid_index && group[index].get_rect().width() != 0
				    && group[index].get_rect().height() != 0)
					shadow_rect = get_extent(shadow_rect, group[index].get_rect());
			}
			break;
		}
	}
	frame_extent = frame_rect;
	shadow_extent = shadow_rect;
}

}

VA(0x007491e0, 0xc1)
t_image_sequence_base_base::~t_image_sequence_base_base()
{
}

// Dead in retail (never called): only an editor of images changes a sequence.
//
// Evidence: delete_layer(), which only these need, is still in the table of virtual functions. The
// size and the calls of the six are those of the debug build.
void t_image_sequence_base_base::delete_frame(int frame_num)
{
	int last;

	assert(frame_num >= 0 && frame_num < get_frame_count());
	last = m_frame_info_vector.size() - 1;
	for (; frame_num < last; frame_num++)
		m_frame_info_vector[frame_num].frame = m_frame_info_vector[frame_num + 1].frame;
	if (m_frame_info_vector[last].shadow == empty_frame_index())
		m_frame_info_vector.pop_back();
	else
		m_frame_info_vector[last].frame = empty_frame_index();
	resync_frames();
}

// Dead in retail (never called).
void t_image_sequence_base_base::delete_shadow(int frame_num)
{
	int last;

	assert(frame_num >= 0 && frame_num < get_frame_count());
	last = m_frame_info_vector.size() - 1;
	for (; frame_num < last; frame_num++)
		m_frame_info_vector[frame_num].shadow = m_frame_info_vector[frame_num + 1].shadow;
	if (m_frame_info_vector[last].frame == empty_frame_index())
		m_frame_info_vector.pop_back();
	else
		m_frame_info_vector[last].shadow = empty_frame_index();
	resync_frames();
}

// Dead in retail (never called).
void t_image_sequence_base_base::duplicate_frame(int frame_num)
{
	int i;

	assert(frame_num >= 0 && frame_num < get_frame_count());
	if (m_frame_info_vector.back().frame != empty_frame_index())
		m_frame_info_vector.push_back(t_image_sequence_frame_info());
	for (i = m_frame_info_vector.size() - 1; i > frame_num; i--)
		m_frame_info_vector[i].frame = m_frame_info_vector[i - 1].frame;
	resync_frames();
}

// Dead in retail (never called).
void t_image_sequence_base_base::duplicate_shadow(int frame_num)
{
	int i;

	assert(frame_num >= 0 && frame_num < get_frame_count());
	if (m_frame_info_vector.back().shadow != empty_frame_index())
		m_frame_info_vector.push_back(t_image_sequence_frame_info());
	for (i = m_frame_info_vector.size() - 1; i > frame_num; i--)
		m_frame_info_vector[i].shadow = m_frame_info_vector[i - 1].shadow;
	resync_frames();
}

// Dead in retail (never called).
void t_image_sequence_base_base::move_frame(int from, int to)
{
	int           i;
	unsigned long frame;

	assert(from >= 0 && from < get_frame_count());
	assert(to >= 0 && to < get_frame_count());
	if (from == to)
		return;
	frame = m_frame_info_vector[from].frame;
	i = from;
	if (from < to)
	{
		for (; i < to; i++)
			m_frame_info_vector[i].frame = m_frame_info_vector[i + 1].frame;
	}
	else
	{
		for (; i > to; i--)
			m_frame_info_vector[i].frame = m_frame_info_vector[i - 1].frame;
	}
	m_frame_info_vector[to].frame = frame;
	resync_frames();
}

// Dead in retail (never called).
void t_image_sequence_base_base::move_shadow(int from, int to)
{
	int           i;
	unsigned long shadow;

	assert(from >= 0 && from < get_frame_count());
	assert(to >= 0 && to < get_frame_count());
	if (from == to)
		return;
	shadow = m_frame_info_vector[from].shadow;
	i = from;
	if (from < to)
	{
		for (; i < to; i++)
			m_frame_info_vector[i].shadow = m_frame_info_vector[i + 1].shadow;
	}
	else
	{
		for (; i > to; i--)
			m_frame_info_vector[i].shadow = m_frame_info_vector[i - 1].shadow;
	}
	m_frame_info_vector[to].shadow = shadow;
	resync_frames();
}

// Finds out from the frames what each layer is. Layers that no frame uses go away, the
// others get their names again.
//
// Dead in retail (never called): the six functions above use it.
//
// Evidence: size and calls are those of the debug build. layer_count is not lowered when a layer
// goes, so the last loop runs past the end of both lists: all distances are taken there, and a
// decrement would need 9 bytes more.
void t_image_sequence_base_base::resync_frames()
{
	int                       layer_count = get_layer_count();
	std::vector<t_layer_info> info(layer_count, t_layer_info());
	int                       frame_count = get_frame_count();
	int                       i;
	int                       j;

	for (int frame_num = 0; frame_num < frame_count; frame_num++)
	{
		t_image_sequence_frame_info& layers = m_frame_info_vector[frame_num];

		if (layers.frame != empty_frame_index())
		{
			assert(layers.frame < layer_count);

			t_layer_info& layer = info[layers.frame];

			assert(layer.type == k_layer_none || layer.type == k_layer_frame);
			layer.type = k_layer_frame;
			layer.frames.push_back(frame_num);
		}
		if (layers.shadow != empty_frame_index())
		{
			assert(layers.shadow < layer_count);

			t_layer_info& layer = info[layers.shadow];

			assert(layer.type == k_layer_none || layer.type == k_layer_shadow);
			layer.type = k_layer_shadow;
			layer.frames.push_back(frame_num);
		}
	}
	i = layer_count;
	while (i > 0)
	{
		i--;
		if (info[i].type == k_layer_none)
		{
			delete_layer(i);
			info.erase(info.begin() + i);
			for (j = i; j < layer_count; j++)
			{
				t_layer_info& layer = info[j];
				unsigned long t_image_sequence_frame_info::*member =
					layer.type == k_layer_frame ? &t_image_sequence_frame_info::frame : &t_image_sequence_frame_info::shadow;
				std::vector<int>::iterator frame = layer.frames.begin();
				std::vector<int>::iterator end = layer.frames.end();

				for (; frame != end; frame++)
				{
					unsigned long& layer_num = m_frame_info_vector[*frame].*member;

					assert(layer_num == j + 1);
					layer_num--;
				}
			}
		}
	}
	for (i = 0; i < layer_count; i++)
	{
		t_bitmap_layer& layer = get_layer_base(i);
		t_layer_info&   layer_info = info[i];

		layer.set_name(build_layer_name(layer_info));
	}
}

// Evidence: the debug build has it, without a statement too, and only set_frames calls it there.
void t_image_sequence_base_base::caluate_frame_rect_lists()
{
}

// Builds the sequence from the layers of a bitmap group. A layer whose name gives frame numbers
// is the picture or the shadow of those frames; a layer whose name begins with "base_frame" or
// "base_shadow" lies under all frames and makes the sequence one with a base; any other layer is
// left out. It fails when two layers want to be the picture, or the shadow, of the same frame,
// and when no layer names a frame.
//
//     layers                       frame_info    0  1  2
//       0  "frame 1 3"               frame       0  2  0
//       1  "shadow 1 2 3"            shadow      1  1  1
//       2  "frame 2"
//       3  "base_shadow"           m_base_shadow 3
//
// The numbers in the names count from 1.
VA(0x007492b0, 0x870)
bool t_image_sequence_24::set_frames(t_bitmap_group_24 const& frames)
{
	t_bitmap_group_24::const_iterator layer;
	int                               frame_count = 0;
	t_screen_rect                     base_shadow_rect;
	t_screen_rect                     base_frame_rect;

	m_sequence_type = k_sequence_simple;
	m_base_frame = k_no_base_layer;
	m_base_shadow = k_no_base_layer;
	m_draw_base_frame = true;
	for (layer = frames.begin(); layer != frames.end(); layer++)
	{
		t_layer_info info;

		if (parse_layer_name(layer->get_name().c_str(), info))
		{
			std::vector<int>::iterator end = info.frames.end();
			std::vector<int>::iterator frame = info.frames.begin();

			for (; frame != end; frame++)
			{
				if (*frame >= frame_count)
					frame_count = *frame + 1;
			}
		}
	}

	t_bitmap_group_24                        new_frames;
	int                                      layer_count = 0;
	std::vector<t_image_sequence_frame_info> frame_info(frame_count);

	for (layer = frames.begin(); layer != frames.end(); layer++)
	{
		t_layer_info info;

		if (parse_layer_name(layer->get_name().c_str(), info))
		{
			std::vector<int>::iterator end = info.frames.end();
			std::vector<int>::iterator frame = info.frames.begin();

			for (; frame != end; frame++)
			{
				t_image_sequence_frame_info& layers = frame_info[*frame];
				unsigned long*               index;

				if (info.type == k_layer_frame)
					index = &layers.frame;
				else
					index = &layers.shadow;
				if (*index != std::numeric_limits<unsigned long>::max())
					return false;
				*index = new_frames.size();
			}
			new_frames.push_back(*layer);
			layer_count++;
		}
		else
		{
			if (memicmp(layer->get_name().c_str(), "base_shadow", 11) == 0)
			{
				m_sequence_type = k_sequence_with_base;
				m_base_shadow = layer_count;
				new_frames.push_back(*layer);
				layer_count++;
				base_shadow_rect = layer->get_rect();
			}
			if (memicmp(layer->get_name().c_str(), "base_frame", 10) == 0)
			{
				m_sequence_type = k_sequence_with_base;
				m_base_frame = layer_count;
				new_frames.push_back(*layer);
				layer_count++;
				base_frame_rect = layer->get_rect();
			}
		}
	}
	m_offset = t_screen_point(0, 0);
	compute_extents(new_frames, frame_info, m_frame_extent, m_shadow_extent);
	m_frames.swap(new_frames);
	m_frame_info_vector.swap(frame_info);
	if (m_base_shadow != k_no_base_layer)
		m_shadow_extent = get_extent(m_shadow_extent, base_shadow_rect);
	if (m_base_frame != k_no_base_layer)
		m_frame_extent = get_extent(m_frame_extent, base_frame_rect);
	if (m_frame_info_vector.size() == 0)
		return false;
	caluate_frame_rect_lists();
	return true;
}

// The three numbers of version 3 are lost: set_frames finds them out again.
VA(0x00749b20, 0x153)
bool t_image_sequence_24::read(std::streambuf& stream)
{
	int version;

	try
	{
		version = get<unsigned short>(stream);
		if (version >= k_version_with_sequence_type)
		{
			m_sequence_type = get<unsigned short>(stream);
			m_base_frame = get<short>(stream);
			m_base_shadow = get<short>(stream);
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return read_version(stream, version, NULL);
}

VA(0x00749c80, 0x23b)
bool t_image_sequence_24::read_version(std::streambuf& stream, int version, std::string* name)
{
	t_bitmap_group_24 frames;
	t_screen_point    offset;
	std::string       new_name;

	try
	{
		if (!frames.read(stream))
			return false;
		stream >> offset;
		if (version == 1)
			stream >> new_name;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	if (!set_frames(frames))
		return false;
	set_offset(offset);
	if (name != NULL)
		new_name.swap(*name);
	return true;
}

// Dead in retail (never called).
bool t_image_sequence_24::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<unsigned short>(stream, m_sequence_type);
		put<short>(stream, m_base_frame);
		put<short>(stream, m_base_shadow);

		if (!get_frames().write(stream))
			return false;
		stream << get_offset();
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00749ec0, 0x24c)
t_image_sequence::t_image_sequence(t_image_sequence_24 const& sequence, t_screen_point const& offset)
{
	t_bitmap_group                           frames(sequence.get_frames());
	std::vector<t_image_sequence_frame_info> frame_info;

	copy_frame_info_vector(sequence.get_frame_info_vector(), frame_info);
	m_offset = sequence.get_offset() + offset;
	m_frame_extent = sequence.get_rect() + offset;
	m_shadow_extent = sequence.get_shadow_rect() + offset;
	m_frames.swap(frames);
	m_frame_info_vector.swap(frame_info);
	m_sequence_type = sequence.get_sequence_type();
	m_base_frame = sequence.get_base_frame();
	m_base_shadow = sequence.get_base_shadow();
}

// Retail bug: the rectangles hold the scaled frames only, without the base frame
// and the base shadow.
VA(0x0074a110, 0x241)
t_image_sequence::t_image_sequence(t_image_sequence_24 const& sequence, double scale, t_screen_point const& offset)
{
	t_bitmap_group frames;

	{
		t_bitmap_group_24&       source = const_cast<t_image_sequence_24&>(sequence).get_frames();
		t_bitmap_group_offsetter offsetter(source, sequence.get_offset() + offset);

		scale_group(source, frames, scale);
	}

	std::vector<t_image_sequence_frame_info> frame_info;

	copy_frame_info_vector(sequence.get_frame_info_vector(), frame_info);
	m_offset = t_screen_point(0, 0);
	compute_extents(frames, frame_info, m_frame_extent, m_shadow_extent);
	m_frames.swap(frames);
	m_frame_info_vector.swap(frame_info);
	m_sequence_type = sequence.get_sequence_type();
	m_base_frame = sequence.get_base_frame();
	m_base_shadow = sequence.get_base_shadow();
}
