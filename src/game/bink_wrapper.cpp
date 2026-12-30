#include "precompiled.h"

#include "bink_wrapper.h"

#include <bink.h>
#include <stdio.h>

#include "convert_16_bit.h"
#include "resource_directory.h"
#include "resource_traits.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

DATA_AT(0x0097d618)
char const t_resource_traits<t_bink_wrapper>::prefix[] = "bink";
// Dead in retail (never read).
DATA_AT(0x0097d620)
char const t_resource_traits<t_bink_wrapper>::extension[] = "bik";

namespace
{
	// The volumes of Bink.
	DATA_AT(0x00a5abbc)
	int k_bink_range = 32768;
	DATA_AT(0x00a5abc0)
	int k_bink_max = 32768;
	// Dead in retail (never read).
	DATA_AT(0x00a5abc4)
	int k_sound_vol_count = 11;
	DATA_AT(0x00aa1458)
	int k_bink_min = 0;

	VA(0x0058d4f0, 0x45)
	int convert_voulme_to_bink_volume(int volume)
	{
		int linear_volume = get_linear_volume(volume);
		int result = static_cast<float>(k_bink_range) * linear_volume * 0.01f + k_bink_min;

		if (result < k_bink_min)
			result = k_bink_min;
		if (result > k_bink_max)
			result = k_bink_max;
		return result;
	}
}

static int count_mask_bits16(int mask)
{
	int count = 0;

	for (int i = 0; i < 16; i++)
	{
		if (mask & 1)
			count++;
		mask >>= 1;
	}
	return count;
}

VA(0x0058d540, 0xb7)
t_bink_wrapper::t_bink_wrapper()
{
	reset_vars();
}

// Dead in retail (never called).
t_bink_wrapper::t_bink_wrapper(std::string name)
{
	reset_vars();
	m_bink_resource_name = name;
}

VA(0x0058d620, 0x15c)
t_bink_wrapper::~t_bink_wrapper()
{
	cleanup();
}

VA(0x0058d780, 0x2c)
unsigned int t_bink_wrapper::get_total_time()
{
	BINKSUMMARY summary;

	BinkGetSummary(m_bink, &summary);
	return summary.TotalFrames / summary.FrameRate * 1000;
}

// Dead in retail (never called).
//
// Evidence: the debug build has it without a call. That it returns true and not false is ours.
bool t_bink_wrapper::read(std::streambuf& stream)
{
	return true;
}

// Dead in retail (never called): a film is played from the resource file and
// never written into one.
//
// FLAGGED FOR CLEANUP (a placeholder): the body is ours. Known are the name, the size in the debug
// build, which this body does not reach, the text "rb", which Complete has among the data of this
// source, and that it is the first function to name ftell and fread (docs/cleanup/levers.md).
bool t_bink_wrapper::write(std::streambuf& stream) const
{
	FILE* file = fopen(m_bink_resource_name.c_str(), "rb");

	if (file == NULL)
		return false;
	fseek(file, 0, SEEK_END);

	int   size = ftell(file);
	char* data = new char[size];

	fseek(file, 0, SEEK_SET);

	bool result = fread(data, 1, size, file) == size && ::write(stream, data, size) == size;

	delete[] data;
	fclose(file);
	return result;
}

VA(0x0058d7b0, 0x11)
void t_bink_wrapper::pause()
{
	if (m_bink == NULL)
		return;
	BinkPause(m_bink, 1);
}

// Dead in retail (never called).
void t_bink_wrapper::resume()
{
	if (m_bink == NULL)
		return;
	BinkPause(m_bink, 0);
}

VA(0x0058d7d0, 0x14d)
void t_bink_wrapper::set_bink_resource_name(std::string name)
{
	m_bink_resource_name = name;
}

// Dead in retail (never called): a bink window paints with the bitmap itself. Draws a part of the
// picture to the top left corner of `rect`.
//
// Evidence: size and all calls are those of the debug build, and so is the test of the bitmap.
// Chosen for the match, not proven: which of the two rectangles is the part and which the place.
void t_bink_wrapper::draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& source_rect,
                             t_screen_rect const& rect)
{
	if (m_bink_bitmap.get() == NULL)
		return;

	t_screen_point point(rect.left, rect.top);

	draw(bitmap, point, *m_bink_bitmap, source_rect);
}

VA(0x0058d920, 0x47)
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
VA(0x0058d970, 0x8b)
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
	t_memory_bitmap<unsigned short>& bitmap = *m_bink_bitmap;

	BinkDoFrame(m_bink);
	BinkCopyToBuffer(m_bink, bitmap.get_data_ptr(), m_bink->Width * sizeof(unsigned short), m_bink->Height, 0, 0,
	                 m_surface_type);
	BinkGetRects(m_bink, BINKSURFACEFAST);
	BinkNextFrame(m_bink);
	m_is_new_frame = true;
}

VA(0x0058da00, 0xcb)
void t_bink_wrapper::get_dirty_screen_rects(std::list<t_screen_rect>& rects) const
{
	if (m_bink == NULL)
		return;
	for (int i = 0; i < m_bink->NumRects; i++)
	{
		t_screen_rect rect(m_bink->FrameRects[i].Left, m_bink->FrameRects[i].Top,
		                   m_bink->FrameRects[i].Left + m_bink->FrameRects[i].Width,
		                   m_bink->FrameRects[i].Top + m_bink->FrameRects[i].Height);

		rects.push_back(rect);
	}
}

VA(0x0058dad0, 0x353)
bool t_bink_wrapper::open_bink_stream(bool loops, int volume, bool selects_sound_track, int sound_track)
{
	DATA_AT(0x00aa145c)
	static int is_sound_system_set = 0;

	cleanup();
	m_volume = volume;
	m_loops = loops;
	if (m_bink_resource_name.empty())
		return false;
	m_file = find_resource_file_handle(m_bink_resource_name);
	if (m_file.get() == NULL)
		return false;

	int offset = find_resource_offset(m_bink_resource_name);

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
	m_bink_bitmap.reset(new t_memory_bitmap<unsigned short>(m_bink->Width, m_bink->Height));
	m_surface_type = BINKSURFACE555;

	int red_bits = count_mask_bits16(g_red_16_bit_mask);
	int green_bits = count_mask_bits16(g_green_16_bit_mask);
	int blue_bits = count_mask_bits16(g_blue_16_bit_mask);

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

	// Chosen for the match, not proven: the debug build has 7 bytes here that nothing
	// reads; the name is ours.
	int result = 0;

	BinkSetVolume(m_bink, convert_voulme_to_bink_volume(g_bink_volume));
	return true;
}

VA(0x0058de30, 0x77)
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

VA(0x0058deb0, 0x44)
void t_bink_wrapper::reset_vars()
{
	m_bink = NULL;
	m_bink_bitmap.reset();
	m_surface_type = 0;
	m_is_finished_playing = false;
	m_is_new_frame = false;
	m_loops = false;
	m_direct_sound = NULL;
	m_volume = 0;
}
