// Sounds: what the game knows of one before it plays it.
#ifndef SOUND_H
#define SOUND_H

#include "counted_object.h"
#include "counted_ptr.h"

#include <streambuf>

class t_playing_sound;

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
	int m_unknown_c;            // the last number of the header, which the game never uses
	int m_samples_per_second;
	int m_size;
};

// The samples of a sound, one piece after the other.
class t_sound_stream : public t_counted_object
{
public:
	// Returns the number of bytes, which is less than size at the end.
	virtual int read(void* data, unsigned long size) = 0;
};

// A sound in one of the formats that the game knows.
class t_abstract_sound : public t_counted_object, public t_sound_header
{
public:
	virtual char const*                   get_extension() const = 0;
	virtual t_counted_ptr<t_sound_stream> get_stream() const = 0;
	virtual bool                          is_mp3() const = 0;
};

// A sound that the game can play.
class t_sound
{
public:
	t_sound(t_abstract_sound* sound)
		: m_sound(sound)
	{
	}

	t_counted_ptr<t_playing_sound> play(int volume, bool unknown_2, bool unknown_3) const;

protected:
	t_counted_ptr<t_abstract_sound> m_sound;
};

#endif
