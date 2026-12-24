// The pictures of something that moves, for every action and direction.
//
// Evidence: only the size and the first base are described; the type information of the executable has both.
#ifndef ACTOR_MODEL_H
#define ACTOR_MODEL_H

#include "counted_object.h"

template <class t_definition>
class t_actor_model : public t_counted_object
{
private:
	char m_unknown_8[0x244];
};

#endif
