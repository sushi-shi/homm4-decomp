// Waits while a combat runs on the computer of the defender, another player of a network game, and
// takes over the results.
//
// Evidence: new in Complete. The names of the class and of its functions are
// those of homm4-symbols.
#ifndef COMBAT_RESULTS_LISTENER_H
#define COMBAT_RESULTS_LISTENER_H

#include "army.h"
#include "artifact.h"
#include "basic_dialog.h"
#include "combat_result.h"
#include "counted_ptr.h"
#include "network_message.h"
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

	t_counted_ptr<t_army> get_new_army_ptr() const
	{
		return m_new_army;
	}
	t_combat_result       get_result() const
	{
		return m_result;
	}
	void wait_for_results();

private:
	void apply_results();
	void set_default_results();

	t_artifact_list                  m_artifacts; // the booty
	bool                             m_results_applied;
	t_combat_context&                m_context;
	t_counted_ptr<t_network_message> m_message;   // with the results
	t_counted_ptr<t_army>            m_new_army;
	bool                             m_player_left;
	unsigned long                    m_player_id; // of the defender, whose computer has the combat
	t_combat_escape_data const&      m_escape_data;
	t_combat_result                  m_result;
	t_counted_ptr<t_basic_dialog>    m_dialog;
};

#endif
