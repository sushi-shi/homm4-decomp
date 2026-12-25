// The expression that asks whether a hero, an army or any army of a player carries an artifact.
#ifndef SCRIPT_HAS_ARTIFACT_H
#define SCRIPT_HAS_ARTIFACT_H

#include "abstract_script_expression.h"
#include "artifact.h"
#include "script_target_type.h"

class t_creature_array;
class t_creature_stack;
class t_player;

class t_script_has_artifact : public t_abstract_script_boolean_expression
{
public:
	t_script_has_artifact();

	virtual bool evaluate(t_expression_context_hero const& context) const;
	virtual bool evaluate(t_expression_context_town const& context) const;
	virtual bool evaluate(t_expression_context_object const& context) const;
	virtual bool evaluate(t_expression_context_army const& context) const;
	virtual bool evaluate(t_expression_context_global const& context) const;
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

private:
	virtual bool do_evaluate(t_creature_stack const* stack) const;
	virtual bool do_evaluate(t_creature_array const* army) const;
	virtual bool do_evaluate(t_player const* player) const;

	union t_target
	{
		t_script_stack_target  stack;
		t_script_player_target player;
	};

	bool       m_is_player_target;
	t_target   m_target;
	t_artifact m_artifact;
}; // SIZE(t_script_has_artifact, 0x6c)

inline t_script_has_artifact::t_script_has_artifact()
	: m_is_player_target(false)
{
	m_target.stack = t_script_stack_target();
}

template <>
class t_script_boolean_expression<k_script_boolean_has_artifact>
	: public t_script_boolean_expression_base<k_script_boolean_has_artifact, t_script_has_artifact>
{
};

#endif
