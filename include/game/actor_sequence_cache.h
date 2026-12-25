// The image sequences of the actors. All models that use a sequence at the same place share it.
#ifndef ACTOR_SEQUENCE_CACHE_H
#define ACTOR_SEQUENCE_CACHE_H

#include <string>

#include "cached_ptr.h"
#include "screen_point.h"

class t_actor_sequence;

namespace actor_sequence_cache_details
{
	// Each source that includes this header constructs one, so the caches exist
	// before anything uses them.
	class t_initializer
	{
	public:
		t_initializer();
	};

	static t_initializer s_initializer;
}

// The offset is added to that of the sequence.
t_abstract_cache<t_actor_sequence>& get_actor_sequence_cache(std::string const& name, t_screen_point const& offset);
t_abstract_cache<t_actor_sequence>& get_scaled_actor_sequence_cache(std::string const& name, t_screen_point const& offset,
                                                                    double scale);

#endif
