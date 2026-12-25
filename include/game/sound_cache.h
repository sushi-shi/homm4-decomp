// The sounds of the resource files.
#ifndef SOUND_CACHE_H
#define SOUND_CACHE_H

#include <string>

#include "cached_ptr.h"
#include "sound.h"

class t_sound_cache : public t_abstract_cache<t_sound>
{
public:
	t_sound_cache()
		: t_abstract_cache<t_sound>(0)
	{
	}
	t_sound_cache(std::string const& name);
}; // SIZE(t_sound_cache, 0x8)

#endif
