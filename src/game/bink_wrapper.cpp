#include "precompiled.h"

#include "bink_wrapper.h"

#include <stdio.h>

#include "platform/movie.h"
#include "resource_directory.h"
#include "resource_traits.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "platform/file.h"

char const t_resource_traits<t_bink_wrapper>::prefix[] = "bink";
// Never read.
char const t_resource_traits<t_bink_wrapper>::extension[] = "bik";

namespace
{
	// The volumes of Bink.
	i32 k_bink_range = 32768;
	i32 k_bink_max = 32768;
	// Never read.
	i32 k_sound_vol_count = 11;
	i32 k_bink_min = 0;

	i32 convert_voulme_to_bink_volume(i32 volume)
	{
		i32 linear_volume = get_linear_volume(volume);
		i32 result = static_cast<float>(k_bink_range) * linear_volume * 0.01f + k_bink_min;

		if (result < k_bink_min)
			result = k_bink_min;
		if (result > k_bink_max)
			result = k_bink_max;
		return result;
	}
}

t_bink_wrapper::t_bink_wrapper()
{
	reset_vars();
}

// Never called.
t_bink_wrapper::t_bink_wrapper(std::string name)
{
	reset_vars();
	m_bink_resource_name = name;
}

t_bink_wrapper::~t_bink_wrapper()
{
	cleanup();
}

u32 t_bink_wrapper::get_total_time()
{
	return platform::movie_frame_count(m_bink) / platform::movie_frame_rate(m_bink) * 1000;
}

// Never called.
bool t_bink_wrapper::read(std::streambuf& stream)
{
	return true;
}

// Never called: a film is played from the resource file and never written into one.
//
// A placeholder: the body is ours.
bool t_bink_wrapper::write(std::streambuf& stream) const
{
	FILE* file = platform::open_file(m_bink_resource_name.c_str(), "rb");

	if (file == NULL)
		return false;
	fseek(file, 0, SEEK_END);

	i32   size = ftell(file);
	char* data = new char[size];

	fseek(file, 0, SEEK_SET);

	bool result = fread(data, 1, size, file) == size && ::write(stream, data, size) == size;

	delete[] data;
	fclose(file);
	return result;
}

void t_bink_wrapper::pause()
{
	if (m_bink == NULL)
		return;
	platform::pause_movie(m_bink, true);
}

// Never called.
void t_bink_wrapper::resume()
{
	if (m_bink == NULL)
		return;
	platform::pause_movie(m_bink, false);
}

void t_bink_wrapper::set_bink_resource_name(std::string name)
{
	m_bink_resource_name = name;
}

// Never called: a bink window paints with the bitmap itself. Draws a part of the picture to the
// top left corner of `rect`.
void t_bink_wrapper::draw_to(t_abstract_bitmap<u16>& bitmap, t_screen_rect const& source_rect,
                             t_screen_rect const& rect)
{
	if (m_bink_bitmap.get() == NULL)
		return;

	t_screen_point point(rect.left, rect.top);

	draw(bitmap, point, *m_bink_bitmap, source_rect);
}

t_screen_rect t_bink_wrapper::get_bink_rect() const
{
	t_screen_rect result(0, 0, 0, 0);

	if (m_bink == NULL)
		return result;
	result.right = platform::movie_width(m_bink);
	result.bottom = platform::movie_height(m_bink);
	return result;
}

// Retail bug: a film that is played once ends two pictures early. Bink counts from 1, and FrameNum
// is the picture that comes next, so the last two are never decoded.
void t_bink_wrapper::step_bink()
{
	if (m_bink == NULL)
		return;
	if (m_is_frame_due)
	{
		next_frame();
		m_is_frame_due = false;
	}
	if (!platform::movie_frame_is_early(m_bink))
	{
		m_is_frame_due = true;
		if (!m_loops && platform::movie_frame_number(m_bink) == platform::movie_frame_count(m_bink) - 1)
		{
			m_is_finished_playing = true;
			m_is_frame_due = false;
		}
	}
}

void t_bink_wrapper::next_frame()
{
	t_memory_bitmap<u16>& bitmap = *m_bink_bitmap;

	platform::decode_movie_frame(m_bink);
	platform::copy_movie_frame(m_bink, bitmap.get_data_ptr(), platform::movie_width(m_bink) * sizeof(u16),
                            platform::movie_height(m_bink));
	platform::next_movie_frame(m_bink);
	m_is_new_frame = true;
}

void t_bink_wrapper::get_dirty_screen_rects(std::list<t_screen_rect>& rects) const
{
	if (m_bink == NULL)
		return;
	for (i32 i = 0; i < platform::movie_changed_rect_count(m_bink); i++)
	{
		platform::t_movie_rect changed = platform::movie_changed_rect(m_bink, i);
		t_screen_rect          rect(changed.left, changed.top, changed.left + changed.width, changed.top + changed.height);

		rects.push_back(rect);
	}
}

bool t_bink_wrapper::open_bink_stream(bool loops, i32 volume, bool selects_sound_track, i32 sound_track)
{
	cleanup();
	m_volume = volume;
	m_loops = loops;
	if (m_bink_resource_name.empty())
		return false;
	m_file = find_resource_file_handle(m_bink_resource_name);
	if (m_file.get() == NULL)
		return false;

	i32 offset = find_resource_offset(m_bink_resource_name);

	if (m_file->seek(offset, SEEK_SET) != 0)
	{
		cleanup();
		return false;
	}
	// The film's sound plays through the platform's, which this opens. The original hands Bink its DirectSound
	// here, and tells it the kind of the screen's pixels: the platform's are always 5:6:5.
	m_direct_sound = &get_directsound_wrapper();
	m_bink = platform::open_movie(m_file->get_file_handle(), selects_sound_track, sound_track);
	if (m_bink == NULL)
	{
		cleanup();
		return false;
	}
	m_bink_bitmap.reset(new t_memory_bitmap<u16>(platform::movie_width(m_bink), platform::movie_height(m_bink)));
	next_frame();

	// Ours, not proven.
	i32 result = 0;

	platform::set_movie_volume(m_bink, convert_voulme_to_bink_volume(g_bink_volume));
	return true;
}

void t_bink_wrapper::cleanup()
{
	if (m_bink != NULL)
		platform::close_movie(m_bink);
	reset_vars();
	if (m_file.get() != NULL)
	{
		m_file->close();
		m_file = NULL;
	}
}

void t_bink_wrapper::reset_vars()
{
	m_bink = NULL;
	m_bink_bitmap.reset();
	m_is_finished_playing = false;
	m_is_new_frame = false;
	// The original left this unset until the first step of a film.
	m_is_frame_due = false;
	m_loops = false;
	m_direct_sound = NULL;
	m_volume = 0;
}
