// The objects that flinch and take their damage when the key frame of an attack is shown.
//
// Evidence: add (0x005fc5a0), the call operator (0x005fc6a0) and the destructor
// (0x0056d540) show all members.
#ifndef COMBAT_FLINCH_H
#define COMBAT_FLINCH_H

#include <list>
#include <string>

#include "abstract_combat_object.h"
#include "combat_action_message.h"
#include "counted_ptr.h"
#include "handler.h"

class t_attackable_object;
class t_combat_creature;

class t_combat_flinch : public t_handler_base_1<t_combat_creature&>
{
public:
	t_combat_flinch(t_combat_creature& attacker, t_attackable_object& target, t_combat_action_message const& message,
	                bool only_check_robe)
		: m_attacker(attacker), m_message(message)
	{
		add(target, only_check_robe);
	}

	void add(t_attackable_object& target, bool only_check_robe);

	virtual void operator()(t_combat_creature& creature);

protected:
	struct t_flincher
	{
		t_counted_ptr<t_abstract_combat_object> m_object;
		bool                                    m_only_check_robe; // it neither flinches nor takes damage now
	};
	typedef std::list<t_flincher> t_flincher_list;

	t_combat_creature&      m_attacker;
	t_combat_action_message m_message;
	t_flincher_list         m_flinchers;
}; // SIZE(t_combat_flinch, 0x34)

#endif
