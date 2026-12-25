// Sounds: what the game knows of one before it plays it.
#ifndef SOUND_H
#define SOUND_H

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

	// Returns 0 if the game has no sound.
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

enum t_play_state
{
	k_play_state_none = 0,
	k_play_state_first_half = 3,
	k_play_state_second_half = 4
};

// A sound that plays, or that did or will.
class t_playing_sound : public t_counted_object
{
public:
	t_playing_sound(t_sound const& sound);

	virtual int  get_balance() const = 0;
	virtual int  get_volume() const = 0;
	virtual int  get_type() const = 0;
	virtual void fade_out(bool release) = 0;
	virtual bool is_fading_out() const = 0;
	virtual void play(int volume, bool loop, bool fade_in) = 0;
	virtual void set_balance(int balance) = 0;
	virtual void set_volume(int volume, bool fade) = 0;
	virtual void stop(bool release) = 0;

	bool is_playing() const
	{
		return m_is_playing;
	}

protected:
	bool                          m_release;
	bool                          m_loop;
	bool                          m_unknown_a; // Dead in retail (never read): always false; neither the debug build nor Complete names it
	bool                          m_is_playing;
	t_play_state                  m_state;
	int                           m_priority;
	t_sound                       m_sound;
	t_counted_ptr<t_sound_stream> m_stream;
	int                           m_type;
}; // SIZE(t_playing_sound, 0x20)

// Turns a volume of 0 to 100 into hundredths of a decibel, as DirectSound takes them, and back.
int get_millibel_volume(int volume);
int get_linear_volume(int volume);

void stop_all_sounds();

#endif
