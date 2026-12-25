// A place on the adventure map that gives a quest: a script that runs when an army comes, and
// a condition for the end.
//
// Evidence: the debug map has the class.
#ifndef QUEST_ORIGIN_SITE_H
#define QUEST_ORIGIN_SITE_H

#include <bitset>
#include <streambuf>
#include <string>

#include "abstract_script_action.h"
#include "abstract_script_expression.h"
#include "counted_ptr.h"
#include "owned_adv_object.h"
#include "player_color.h"
#include "va.h"

class t_abstract_adventure_map;

class t_quest_origin_site : public t_stationary_adventure_object
{
public:
	t_quest_origin_site(t_stationary_adventure_object const& other);

	VA(0x007ee290, 0x4)
	std::string const& get_quest_log_entry() const
	{
		return m_quest_log_entry;
	}
	std::string const& get_proposal_message() const
	{
		return m_proposal_message;
	}

	virtual std::string get_name() const;
	virtual int         get_version() const = 0;
	virtual void        initialize(t_adventure_map& map);
	virtual void        on_event_record_start();
	virtual void        right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void        update_state();

protected:
	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void on_complete(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame);
	virtual void on_completed(t_army* army, t_level_map_point_2d point, t_direction direction,
	                          t_adventure_frame* frame); // on a visit after that
	virtual void on_initial_visit(t_army* army, t_level_map_point_2d point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void on_revisited(t_army* army, t_level_map_point_2d point, t_direction direction,
	                          t_adventure_frame* frame); // before the quest is completed
	virtual void place(t_adventure_map& map, t_adv_map_point const& point);

	bool                                        get_completed(t_player_color color) const;
	t_abstract_script_boolean_expression const& get_completion_condition() const;
	std::string const&                          get_progress_message() const
	{
		return m_progress_message;
	}
	std::string const& get_site_name() const
	{
		return m_site_name;
	}
	t_abstract_script_action const&             get_triggered_script() const;
	bool                                        get_visited(t_player_color color) const;
	// Whether the condition of the quest holds for the army now. get_completed() says whether
	// a player has finished it.
	bool                                        is_completed(t_creature_array const& army) const;
	bool read_data(std::streambuf& stream, int* script_version);
	bool read_from_map_impl(std::streambuf& stream, t_progress_handler* handler, int version);
	bool read_version(std::streambuf& stream, int version, int* script_version);
	void set_completed(t_player_color color, bool completed);
	void set_visited(t_player_color color, bool visited);
	bool write_impl(std::streambuf& stream) const;

	t_counted_ptr<t_abstract_script_action>             m_triggered_script; // on every visit
	t_counted_ptr<t_abstract_script_boolean_expression> m_completion_condition;
	std::string                                         m_progress_message; // on a visit before the quest is completed
	std::string                                         m_proposal_message; // on the first visit
	std::string                                         m_quest_log_entry;
	std::bitset<k_max_players>                          m_completed; // by the players
	std::string                                         m_site_name;
	std::bitset<k_max_players>                          m_visited; // by the players
};

#endif
