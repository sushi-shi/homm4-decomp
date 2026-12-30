#include "precompiled.h"

#include "bink_wrapper.h"

#include <bink.h>
// Bink's header has macros named u8, u16 and u32. Take them away again: its u32 is unsigned long.
#include "fixed_ints.h"
#include <stdio.h>

#include "convert_16_bit.h"
#include "resource_directory.h"
#include "resource_traits.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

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

static i32 count_mask_bits16(i32 mask)
{
	i32 count = 0;

	for (i32 i = 0; i < 16; i++)
	{
		if (mask & 1)
			count++;
		mask >>= 1;
	}
	return count;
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
	BINKSUMMARY summary;

	BinkGetSummary(m_bink, &summary);
	return summary.TotalFrames / summary.FrameRate * 1000;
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
	FILE* file = fopen(m_bink_resource_name.c_str(), "rb");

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
	BinkPause(m_bink, 1);
}

// Never called.
void t_bink_wrapper::resume()
{
	if (m_bink == NULL)
		return;
	BinkPause(m_bink, 0);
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
	result.right = m_bink->Width;
	result.bottom = m_bink->Height;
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
	if (BinkWait(m_bink) == 0)
	{
		m_is_frame_due = true;
		if (!m_loops && m_bink->FrameNum == m_bink->Frames - 1)
		{
			m_is_finished_playing = true;
			m_is_frame_due = false;
		}
	}
}

void t_bink_wrapper::next_frame()
{
	t_memory_bitmap<u16>& bitmap = *m_bink_bitmap;

	BinkDoFrame(m_bink);
	BinkCopyToBuffer(m_bink, bitmap.get_data_ptr(), m_bink->Width * sizeof(u16), m_bink->Height, 0, 0,
                  m_surface_type);
	BinkGetRects(m_bink, BINKSURFACEFAST);
	BinkNextFrame(m_bink);
	m_is_new_frame = true;
}

void t_bink_wrapper::get_dirty_screen_rects(std::list<t_screen_rect>& rects) const
{
	if (m_bink == NULL)
		return;
	for (i32 i = 0; i < m_bink->NumRects; i++)
	{
		t_screen_rect rect(m_bink->FrameRects[i].Left, m_bink->FrameRects[i].Top,
                     m_bink->FrameRects[i].Left + m_bink->FrameRects[i].Width,
                     m_bink->FrameRects[i].Top + m_bink->FrameRects[i].Height);

		rects.push_back(rect);
	}
}

bool t_bink_wrapper::open_bink_stream(bool loops, i32 volume, bool selects_sound_track, i32 sound_track)
{
	static i32 is_sound_system_set = 0;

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
	m_direct_sound = &get_directsound_wrapper();
	if (is_sound_system_set == 0)
	{
		BinkSoundUseDirectSound(m_direct_sound->get_directsound_ptr());
		is_sound_system_set = 1;
	}
	if (selects_sound_track)
	{
		BinkSetSoundTrack(sound_track);
		m_bink = BinkOpen(m_file->get_file_handle(), BINKFILEHANDLE | BINKSNDTRACK);
	}
	else
		m_bink = BinkOpen(m_file->get_file_handle(), BINKFILEHANDLE);
	if (m_bink == NULL)
	{
		cleanup();
		return false;
	}
	m_bink_bitmap.reset(new t_memory_bitmap<u16>(m_bink->Width, m_bink->Height));
	m_surface_type = BINKSURFACE555;

	i32 red_bits = count_mask_bits16(g_red_16_bit_mask);
	i32 green_bits = count_mask_bits16(g_green_16_bit_mask);
	i32 blue_bits = count_mask_bits16(g_blue_16_bit_mask);

	if (red_bits == 5)
	{
		if (green_bits == 6 && blue_bits == 5)
			m_surface_type = BINKSURFACE565;
	}
	else if (red_bits == 6)
	{
		if (green_bits == 5)
		{
			if (blue_bits == 5)
				m_surface_type = BINKSURFACE655;
		}
		else if (green_bits == 6)
		{
			if (blue_bits == 4)
				m_surface_type = BINKSURFACE664;
		}
	}
	next_frame();

	// Ours, not proven.
	i32 result = 0;

	BinkSetVolume(m_bink, convert_voulme_to_bink_volume(g_bink_volume));
	return true;
}

void t_bink_wrapper::cleanup()
{
	if (m_bink != NULL)
		BinkClose(m_bink);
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
	m_surface_type = 0;
	m_is_finished_playing = false;
	m_is_new_frame = false;
	// The original left this unset until the first step of a film.
	m_is_frame_due = false;
	m_loops = false;
	m_direct_sound = NULL;
	m_volume = 0;
}
