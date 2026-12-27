// The masks of all kinds of transitions, by their number.
#ifndef TRANSITIONS_H
#define TRANSITIONS_H

#include "fixed_ints.h"

class t_transition_set;

class t_transition_set_group
{
public:
	t_transition_set_group();

	// Reads the masks at the first use.
	t_transition_set const& operator[](i32 index) const;

protected:
	void initialize() const;
};

extern t_transition_set_group g_transition_masks;

#endif
