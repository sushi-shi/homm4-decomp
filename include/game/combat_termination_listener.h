// Hears that a combat ends while something waits for an answer.
//
// Evidence: homm4-symbols has the names, which are guesses.
#ifndef COMBAT_TERMINATION_LISTENER_H
#define COMBAT_TERMINATION_LISTENER_H

class t_combat_termination_listener
{
public:
	virtual ~t_combat_termination_listener()
	{
	}

	virtual void on_combat_terminated() = 0;
}; // SIZE(t_combat_termination_listener, 0x4)

#endif
