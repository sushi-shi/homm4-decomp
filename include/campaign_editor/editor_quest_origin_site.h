// The places of the editor's map that give a quest: the gate, the guard and the hut of a seer.
//
// Evidence: the type information has the five classes. The names of the members are ours. They
// follow those of the game's classes, which read the same files, and the pages of the dialog that
// shows them (progress_message, proposal_message, completed_message, completion_question,
// triggered_script, completion_script and completion_condition). The functions stand in the order
// of the alphabet, so the name of the site cannot be a "site name" here as in the game.
#ifndef EDITOR_QUEST_ORIGIN_SITE_H
#define EDITOR_QUEST_ORIGIN_SITE_H

#include <memory>
#include <string>

#include "editor_script_action.h"
#include "editor_script_expression.h"
#include "editor_scriptable_object.h"
#include "editor_stationary_adv_object.h"
#include "owned_ptr.h"
#include "script_context_type.h"

class t_editor_quest_origin_site : public t_editor_stationary_adv_object, public t_editor_scriptable_object
{
public:
	struct t_data
	{
		t_data();
		t_data(t_data const& other);

		std::string                                     m_custom_name;
		std::string                                     m_quest_log_entry;
		std::string                                     m_proposal_message; // on the first visit
		std::string                                     m_progress_message; // on a visit before the quest is completed
		t_owned_ptr<t_editor_script_action>             m_triggered_script; // on every visit
		t_owned_ptr<t_editor_script_boolean_expression> m_completion_condition;
	}; // SIZE(t_editor_quest_origin_site::t_data, 0x48)

	// What a map says of a site, before the site takes it.
	struct t_state
	{
		t_state();

		bool read(std::streambuf& stream, int version);

		t_owned_ptr<t_data> m_data;
	}; // SIZE(t_editor_quest_origin_site::t_state, 0x4)

	t_editor_quest_origin_site(std::string const& model_name);
	t_editor_quest_origin_site(t_resource_cache<t_adv_object_model> const& model);
	t_editor_quest_origin_site(t_editor_quest_origin_site const& other);
	~t_editor_quest_origin_site();

	virtual void                              accept(t_editor_adv_object_visitor& visitor);
	virtual void                              accept(t_editor_adv_object_visitor& visitor) const;
	virtual void                              enumerate_script_actions(t_editor_script_action_enumeration_client& client) const;
	virtual void                              enumerate_script_expressions(t_editor_script_expression_enumeration_client& client) const;
	virtual void                              export_text(std::ostream& stream) const;
	t_editor_script_boolean_expression const& get_completion_condition() const;
	std::string const&                        get_custom_name() const; // empty: that of the object
	std::string const&                        get_progress_message() const;
	std::string const&                        get_proposal_message() const;
	std::string const&                        get_quest_log_entry() const;
	virtual t_script_context                  get_script_context() const = 0;
	t_editor_script_action const&             get_triggered_script() const;
	virtual bool                              has_text() const;
	virtual void                              import_text(std::istream& stream);
	void                                      set_completion_condition(std::auto_ptr<t_editor_script_boolean_expression> condition);
	void                                      set_custom_name(std::string const& name);
	void                                      set_progress_message(std::string const& message);
	void                                      set_proposal_message(std::string const& message);
	void                                      set_quest_log_entry(std::string const& entry);
	void                                      set_triggered_script(std::auto_ptr<t_editor_script_action> script);

protected:
	bool write_data(std::streambuf& stream) const;

	t_owned_ptr<t_data> m_data;
}; // SIZE(t_editor_quest_origin_site, 0x20)

// An army passes when the condition is true.
class t_editor_quest_gate : public t_editor_quest_origin_site
{
public:
	t_editor_quest_gate(std::string const& model_name)
		: t_editor_quest_origin_site(model_name)
	{
	}
	t_editor_quest_gate(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_quest_origin_site(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_script_context                     get_script_context() const;
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_quest_gate, 0x20)

// A place with a second script, for the end of the quest.
class t_editor_quest_site : public t_editor_quest_origin_site
{
public:
	// The gate reads the origin state directly. The guard and the hut share this base.
	//
	// Evidence: the gate unwinds through 0x585090. The guard and hut unwind the same
	// four bytes through a second destructor at 0x585390 (0x706900 and 0x706a70).
	// A typedef loses that destructor and changes the guard and hut readers.
	struct t_base_state : public t_editor_quest_origin_site::t_state
	{
	};

	struct t_state : public t_base_state
	{
		t_state();

		bool read(std::streambuf& stream, int version);
		bool read_completion_script(std::streambuf& stream);

		std::string                         m_completion_question;
		t_owned_ptr<t_editor_script_action> m_completion_script;
	}; // SIZE(t_editor_quest_site::t_state, 0x18)

	t_editor_quest_site(std::string const& model_name);
	t_editor_quest_site(t_resource_cache<t_adv_object_model> const& model);
	t_editor_quest_site(t_editor_quest_site const& other);
	~t_editor_quest_site();

	virtual void       accept(t_editor_adv_object_visitor& visitor);
	virtual void       accept(t_editor_adv_object_visitor& visitor) const;
	virtual void       enumerate_script_actions(t_editor_script_action_enumeration_client& client) const;
	virtual void       export_text(std::ostream& stream) const;
	std::string const& get_completion_question() const
	{
		return m_completion_question;
	}
	t_editor_script_action const& get_completion_script() const
	{
		return *m_completion_script;
	}
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);
	void         set_completion_question(std::string const& question)
	{
		m_completion_question = question;
	}
	void set_completion_script(std::auto_ptr<t_editor_script_action> script);

protected:
	void swap(t_state& state);
	bool write_data(std::streambuf& stream) const;

private:
	std::string                         m_completion_question; // the player can say no
	t_owned_ptr<t_editor_script_action> m_completion_script;
}; // SIZE(t_editor_quest_site, 0x34)

class t_editor_quest_guard : public t_editor_quest_site
{
public:
	t_editor_quest_guard(std::string const& model_name)
		: t_editor_quest_site(model_name)
	{
	}
	t_editor_quest_guard(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_quest_site(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_script_context                     get_script_context() const;
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_quest_guard, 0x34)

class t_editor_seers_hut : public t_editor_quest_site
{
public:
	t_editor_seers_hut(std::string const& model_name)
		: t_editor_quest_site(model_name)
	{
	}
	t_editor_seers_hut(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_quest_site(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 export_text(std::ostream& stream) const;
	std::string const&                           get_completed_message() const
	{
		return m_completed_message;
	}
	virtual t_script_context get_script_context() const;
	virtual bool             has_text() const;
	virtual void             import_text(std::istream& stream);
	virtual bool             read(std::streambuf& stream);
	void                     set_completed_message(std::string const& message)
	{
		m_completed_message = message;
	}
	virtual bool write(std::streambuf& stream) const;

private:
	std::string m_completed_message; // on a visit after the end of the quest
}; // SIZE(t_editor_seers_hut, 0x44)

#endif
