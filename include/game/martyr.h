// The damage that a martyr takes for another creature.
//
// Evidence: the constructor (0x0078c1e0) shows the members; their names are guesses.
#ifndef MARTYR_H
#define MARTYR_H

#include "counted_ptr.h"
#include "handler.h"

class t_combat_creature;

class t_martyr_action : public t_handler_base
{
public:
	t_martyr_action(t_counted_ptr<t_combat_creature> client, t_counted_ptr<t_combat_creature> martyr, int damage, bool is_permanent);

	virtual void operator()();

protected:
	t_counted_ptr<t_combat_creature> m_client; // Dead in retail (never read): the creature that is protected
	t_counted_ptr<t_combat_creature> m_martyr;
	int                              m_damage;
	bool                             m_is_permanent;
}; // SIZE(t_martyr_action, 0x1c)

#endif
