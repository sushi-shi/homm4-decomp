// Waits while two other players of a network game fight, and takes over what comes out.
//
// Evidence: partial. t_saved_combat::launch (0x0080DFA0) and the destructor 0x006105A0; the names are those of homm4-symbols.
#ifndef COMBAT_RESULTS_LISTENER_H
#define COMBAT_RESULTS_LISTENER_H

#include "army.h"
#include "combat_result.h"
#include "counted_ptr.h"
#include "network_message_processor.h"

class t_combat_context;
struct t_combat_escape_data;

class t_combat_results_listener : public t_network_message_processor
{
public:
	t_combat_results_listener(t_combat_context& context, unsigned long player_id, t_combat_escape_data const& escape_data);
	~t_combat_results_listener();

	virtual void message_processed();
	virtual bool process_message(t_counted_ptr<t_network_message> message);

	t_counted_ptr<t_army> get_new_army_ptr() const;
	t_combat_result       get_result() const
	{
		return m_result;
	}
	void wait_for_results();

private:
	unsigned char         m_unknown_04[0x20 - 4];
	t_counted_ptr<t_army> m_new_army;
	unsigned char         m_unknown_24[0x30 - 0x24];
	t_combat_result       m_result;
	unsigned char         m_unknown_34[4];
};

#endif
