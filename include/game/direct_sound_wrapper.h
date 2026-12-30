// The connection to DirectSound, as the player of the videos needs it.
//
// Evidence: the names of the class and the function are proven, the name of the header is ours.
#ifndef DIRECT_SOUND_WRAPPER_H
#define DIRECT_SOUND_WRAPPER_H

#include "counted_object.h"

struct IDirectSound;
struct _DIG_DRIVER; // of the Miles Sound System

class t_direct_sound_wrapper_base : public t_counted_object
{
public:
	virtual ~t_direct_sound_wrapper_base();

	// Both return NULL if there is none.
	virtual IDirectSound* const get_directsound_ptr();
	virtual _DIG_DRIVER* const  get_miles_digitial_driver();
}; // SIZE(t_direct_sound_wrapper_base, 0x8)

t_direct_sound_wrapper_base& get_directsound_wrapper();

#endif
