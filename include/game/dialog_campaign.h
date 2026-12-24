// The dialog in front of a scenario, for a campaign or for a map alone.
//
// Evidence: partial, from the constructors (0x00678180 and 0x0067cca0). The debug map has the names.
#ifndef DIALOG_CAMPAIGN_H
#define DIALOG_CAMPAIGN_H

#include "counted_ptr.h"
#include "difficulty.h"
#include "window.h"

class t_adventure_map;
class t_campaign_file_header;
class t_multi_scenario_campaign_file_header;

class t_scenario_dialog : public t_window
{
public:
	t_scenario_dialog(t_window* parent, t_counted_ptr<t_campaign_file_header> header, int scenario, bool can_change,
	                  t_adventure_map* map);
	virtual ~t_scenario_dialog();

	t_difficulty get_difficulty() const
	{
		return m_difficulty;
	}
	bool guards_can_move() const
	{
		return m_guards_can_move;
	}

protected:
	t_adventure_map* m_map;
	int              m_unknown_c8;
	t_difficulty     m_difficulty;
	char             m_unknown_d0[0x14];

	t_counted_ptr<t_campaign_file_header> m_header;
	bool                                  m_guards_can_move;
	char                                  m_unknown_ec[0x60];
};

class t_multi_scenario_dialog : public t_scenario_dialog
{
public:
	t_multi_scenario_dialog(t_window* parent, t_counted_ptr<t_multi_scenario_campaign_file_header> header, int scenario,
	                        bool can_change, t_adventure_map* map);
	virtual ~t_multi_scenario_dialog();

protected:
	int                                                  m_unknown_14c;
	t_counted_ptr<t_multi_scenario_campaign_file_header> m_multi_header;
};

#endif
