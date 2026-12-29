// The places of the quests: a gate that opens, a guard that goes away and the hut of a seer.
//
// Evidence: the debug map has the classes.
#ifndef QUEST_SITE_H
#define QUEST_SITE_H

#include <streambuf>
#include <string>

#include "abstract_script_action.h"
#include "counted_ptr.h"
#include "quest_origin_site.h"

enum t_path_search_type;

// An army passes when the condition is true. The script of the gate runs in both cases, when an
// army goes through and when it is stopped.
class t_quest_gate : public t_quest_origin_site
{
public:
	t_quest_gate(t_stationary_adventure_object const& other)
		: t_quest_origin_site(other)
	{
	}

	virtual bool blocks_army(t_creature_array const& army, t_path_search_type search_type) const;
	virtual int  get_version() const;
	virtual bool is_triggered_by(t_creature_array const& army) const;
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual bool trigger_event(t_army& army);
	virtual bool write(std::streambuf& stream) const;
}; // SIZE(t_quest_gate, 0xa8)

// A place with a second script, for the end of the quest.
class t_quest_site : public t_quest_origin_site
{
public:
	t_quest_site(t_stationary_adventure_object const& other);

protected:
	virtual void on_complete(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame);

	std::string const& get_completion_question() const
	{
		return m_completion_question;
	}
	t_abstract_script_action const& get_completion_script() const;
	bool                            read_completion_script(std::streambuf& stream, int version);
	bool                            read_completion_script_from_map(std::streambuf& stream);
	bool                            read_data(std::streambuf& stream, int* script_version);
	bool                            read_from_map_impl(std::streambuf& stream, t_progress_handler* handler, int version);
	bool                            read_version(std::streambuf& stream, int version, int* script_version);
	bool                            write_impl(std::streambuf& stream) const;

private:
	std::string                             m_completion_question; // the player can say no
	t_counted_ptr<t_abstract_script_action> m_completion_script;
}; // SIZE(t_quest_site, 0xbc)

class t_quest_guard : public t_quest_site
{
public:
	t_quest_guard(t_stationary_adventure_object const& other)
		: t_quest_site(other)
	{
	}

	virtual int  get_version() const;
	virtual void on_complete(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame);
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual bool write(std::streambuf& stream) const;
}; // SIZE(t_quest_guard, 0xbc)

class t_seers_hut : public t_quest_site
{
public:
	t_seers_hut(t_stationary_adventure_object const& other)
		: t_quest_site(other)
	{
	}

	virtual int  get_version() const;
	virtual void on_completed(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame);
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual bool write(std::streambuf& stream) const;

private:
	std::string m_completed_message;
}; // SIZE(t_seers_hut, 0xcc)

#endif
