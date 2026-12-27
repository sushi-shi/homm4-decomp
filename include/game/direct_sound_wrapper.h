// The connection to the sound, as the player of the videos needs it: while it holds one, the sound is open.
#ifndef DIRECT_SOUND_WRAPPER_H
#define DIRECT_SOUND_WRAPPER_H

#include "counted_object.h"

class t_direct_sound_wrapper_base : public t_counted_object
{
public:
	virtual ~t_direct_sound_wrapper_base();
};

t_direct_sound_wrapper_base& get_directsound_wrapper();

#endif
