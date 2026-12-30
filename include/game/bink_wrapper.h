// A film that the Bink library plays into a bitmap.
//
// Evidence: the constructor (0x0058d540), next_frame (0x0058d970), cleanup (0x0058de30) and
// open_bink_stream (0x0058dad0) have the members; the debug map has the names of the functions,
// those of the members are ours.
#ifndef BINK_WRAPPER_H
#define BINK_WRAPPER_H

#include <list>
#include <streambuf>
#include <string>

#include "abstract_bitmap.h"
#include "abstract_file.h"
#include "counted_ptr.h"
#include "direct_sound_wrapper.h"
#include "owned_ptr.h"
#include "resource_traits.h"
#include "screen_rect.h"

struct BINK;

class t_bink_wrapper
{
public:
	t_bink_wrapper();
	t_bink_wrapper(std::string name);
	virtual ~t_bink_wrapper();

	void                                                 cleanup();
	void draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& source_rect,
	             t_screen_rect const& rect);
	t_owned_ptr<t_memory_bitmap<unsigned short> > const& get_bink_bitmap() const
	{
		return m_bink_bitmap;
	}
	t_screen_rect get_bink_rect() const; // the size of the film
	// Adds what the last picture changed.
	void         get_dirty_screen_rects(std::list<t_screen_rect>& rects) const;
	unsigned int get_total_time(); // in milliseconds
	bool         is_bink_open()
	{
		if (m_bink != NULL)
			return true;
		return false;
	}
	// True once for each picture.
	bool is_new_frame()
	{
		bool result = m_is_new_frame;

		m_is_new_frame = false;
		return result;
	}
	bool is_finished_playing()
	{
		return m_is_finished_playing;
	}
	// The volume is not used: the one of the options counts.
	bool open_bink_stream(bool loops, int volume, bool selects_sound_track, int sound_track);
	void pause();
	bool read(std::streambuf& stream);
	void reset_vars();
	void resume();
	void set_bink_resource_name(std::string name);
	// Shows the next picture when its time has come.
	void step_bink();
	bool write(std::streambuf& stream) const;

protected:
	void next_frame(); // decodes a picture into the bitmap

	BINK*                                         m_bink;
	int                                           m_unknown_08; // Dead in retail (never used): neither the debug build nor Complete names it
	std::string                                   m_unknown_0c; // Dead in retail (never used): the constructor shows it, nothing names it
	std::string                                   m_bink_resource_name;
	t_owned_ptr<t_memory_bitmap<unsigned short> > m_bink_bitmap;
	std::string                                   m_unknown_30; // Dead in retail (never used): the constructor shows it, nothing names it
	t_counted_ptr<t_abstract_file>                m_file;
	bool                                          m_is_finished_playing;
	bool                                          m_is_new_frame;
	bool                                          m_loops;
	t_counted_ptr<t_direct_sound_wrapper_base>    m_direct_sound;
	int                                           m_volume;
	int                                           m_surface_type; // the kind of the pixels
	bool                                          m_is_frame_due;
}; // SIZE(t_bink_wrapper, 0x58)

template <>
class t_resource_traits<t_bink_wrapper>
{
public:
	static char const prefix[];
	static char const extension[];
};

#endif
