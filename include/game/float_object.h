// Lifts an adventure object off the map while it changes, and has it drawn anew afterwards.
#ifndef FLOAT_OBJECT_H
#define FLOAT_OBJECT_H

#include "adventure_object.h"

class t_float_object
{
public:
	t_float_object(t_adventure_object* object)
		: m_object(object)
	{
		object->on_move_begin();
	}
	~t_float_object()
	{
		m_object->on_move_end();
	}

private:
	t_adventure_object* m_object;
};

#endif
