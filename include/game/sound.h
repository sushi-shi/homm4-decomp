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

// A sound that the game can play.
class t_sound
{
public:
	t_counted_ptr<t_playing_sound> play(int volume, bool unknown_2, bool unknown_3) const;

	// More members follow.
};

#endif
