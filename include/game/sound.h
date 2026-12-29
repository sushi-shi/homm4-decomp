// Sounds while they play.
#ifndef SOUND_H
#define SOUND_H

#include "abstract_sound.h"
#include "counted_object.h"
#include "counted_ptr.h"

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
	bool                          m_release; // Dead in retail (never read): whether stop() gives the buffer back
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
