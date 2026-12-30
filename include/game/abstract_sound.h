// A sound as the game keeps it: its format, its samples and the formats that it knows.
//
// Ours, not proven: that these classes have a header of their own, and its name.
#ifndef ABSTRACT_SOUND_H
#define ABSTRACT_SOUND_H

#include "fixed_ints.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "resource_traits.h"

#include <streambuf>

class t_sound_header
{
public:
	t_sound_header();

	virtual bool read(std::streambuf& stream);

	i32 get_bits_per_sample() const
	{
		return m_bits_per_sample;
	}
	i32 get_channels() const
	{
		return m_channels;
	}
	i32 get_samples_per_second() const
	{
		return m_samples_per_second;
	}
	// The number of bytes of the samples, expanded if the sound is compressed.
	i32 get_size() const
	{
		return m_size;
	}

protected:
	i32 m_bits_per_sample;
	i32 m_channels;
	i32 m_unknown_c;            // Never read: 1 in all sounds of the game but sound.castle.chaos.die, which has 3
	i32 m_samples_per_second;
	i32 m_size;
};

// The samples of a sound, one piece after the other.
class t_sound_stream : public t_counted_object
{
public:
	// Returns the number of bytes, which is less than size at the end.
	virtual i32 read(void* data, u32 size) = 0;
};

// A sound in one of the formats that the game knows.
class t_abstract_sound : public t_counted_object, public t_sound_header
{
public:
	virtual char const*                   get_extension() const = 0;
	virtual t_counted_ptr<t_sound_stream> get_stream() const = 0;
	virtual bool                          is_mp3() const = 0;
};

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
	t_counted_ptr<t_playing_sound> play(i32 volume, bool loop = false, bool fade_in = false) const;

	t_counted_ptr<t_abstract_sound> m_sound;
};

template <>
class t_resource_traits<t_sound>
{
public:
	static char const prefix[];
	static char const wave_extension[];
	static char const mp3_extension[];
};

#endif
