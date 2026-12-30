// A sound as the game keeps it: its format, its samples and the formats that it knows.
//
// Chosen for the match, not proven: that these classes have a header of their own, and its name.
// The debug build shows that sound_cache.cpp does not see `t_playing_sound`; a header for that
// class alone would do the same.
#ifndef ABSTRACT_SOUND_H
#define ABSTRACT_SOUND_H

#include "counted_object.h"
#include "counted_ptr.h"
#include "resource_traits.h"

#include <streambuf>

class t_sound_header
{
public:
	t_sound_header();

	virtual bool read(std::streambuf& stream);

	int get_bits_per_sample() const
	{
		return m_bits_per_sample;
	}
	int get_channels() const
	{
		return m_channels;
	}
	int get_samples_per_second() const
	{
		return m_samples_per_second;
	}
	// The number of bytes of the samples, expanded if the sound is compressed.
	int get_size() const
	{
		return m_size;
	}

protected:
	int m_bits_per_sample;
	int m_channels;
	int m_unknown_c;            // Dead in retail (never read): 1 in all sounds of the game but sound.castle.chaos.die, which has 3
	int m_samples_per_second;
	int m_size;
};

// The samples of a sound, one piece after the other.
class t_sound_stream : public t_counted_object
{
public:
	// Returns the number of bytes, which is less than size at the end.
	virtual int read(void* data, unsigned long size) = 0;
}; // SIZE(t_sound_stream, 0x8)

// A sound in one of the formats that the game knows.
class t_abstract_sound : public t_counted_object, public t_sound_header
{
public:
	virtual char const*                   get_extension() const = 0;
	virtual t_counted_ptr<t_sound_stream> get_stream() const = 0;
	virtual bool                          is_mp3() const = 0;
}; // SIZE(t_abstract_sound, 0x20)

class t_playing_sound;

// A sound that the game can play.
class t_sound
{
public:
	t_sound(t_abstract_sound* sound)
		: m_sound(sound)
	{
	}

	// Returns NULL if the game has no sound.
	t_counted_ptr<t_playing_sound> play(int volume, bool loop = false, bool fade_in = false) const;

	t_counted_ptr<t_abstract_sound> m_sound;
}; // SIZE(t_sound, 0x4)

template <>
class t_resource_traits<t_sound>
{
public:
	static char const prefix[];
	static char const wave_extension[];
	static char const mp3_extension[];
};

#endif
