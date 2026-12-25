// The effects of artifacts: one object for each thing that an artifact does.
//
// An effect says what kind it is, whom it serves and how strong it is. Kinds that need to
// know more have a class of their own. A visitor goes through the effects of a hero and
// gets each one by its class.
#ifndef ARTIFACT_EFFECT_H
#define ARTIFACT_EFFECT_H

#include <streambuf>
#include <vector>

#include "artifact_effect_type.h"
#include "counted_object.h"
#include "counted_ptr.h"

class t_artifact_effect_visitor;

class t_artifact_effect : public t_counted_object
{
public:
	virtual ~t_artifact_effect();

	virtual bool                   accept(t_artifact_effect_visitor& visitor);
	virtual t_artifact_effect*     clone() const = 0;
	virtual t_artifact_effect_type get_effect() const = 0;
	virtual int                    get_level() const; // of the spell that it has; decides where a shop sells it
	virtual bool                   read(std::streambuf& stream);
	virtual bool                   write(std::streambuf& stream) const;

	int get_amount() const
	{
		return m_amount;
	}
	t_artifact_target get_target() const
	{
		return m_target;
	}

protected:
	t_artifact_effect()
	{
		m_target = k_artifact_target_owner;
		m_amount = 0;
	}

	void init(t_artifact_target target, int amount)
	{
		m_target = target;
		m_amount = amount;
	}

	t_artifact_target m_target;
	int               m_amount;
}; // SIZE(t_artifact_effect, 0x10)

class t_artifact_effect_list : public std::vector<t_counted_ptr<t_artifact_effect> >
{
}; // SIZE(t_artifact_effect_list, 0x10)

// A new effect of that kind without content.
t_counted_ptr<t_artifact_effect> create_effect(t_artifact_effect_type type);

namespace t_artifact_prop
{
	// An effect that is the only one with its class.
	template <t_artifact_effect_type t_type>
	class t_base : public t_artifact_effect
	{
	public:
		virtual t_artifact_effect_type get_effect() const;
	};

	template <t_artifact_effect_type t_type>
	t_artifact_effect_type t_base<t_type>::get_effect() const
	{
		return t_type;
	}
}

#endif
