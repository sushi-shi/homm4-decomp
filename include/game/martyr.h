// The damage that a martyr takes for another creature.
#ifndef MARTYR_H
#define MARTYR_H

#include "fixed_ints.h"
#include "counted_ptr.h"
#include "handler.h"

class t_combat_creature;

class t_martyr_action : public t_handler_base
{
public:
	t_martyr_action(t_counted_ptr<t_combat_creature> client, t_counted_ptr<t_combat_creature> martyr, i32 damage, bool is_permanent);

	virtual void operator()();

protected:
	t_counted_ptr<t_combat_creature> m_client; // Never read: the creature that is protected
	t_counted_ptr<t_combat_creature> m_martyr;
	i32                              m_damage;
	bool                             m_is_permanent;
};

#endif
