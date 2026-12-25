#include "precompiled.h"

#include "artifact_prop_ability.h"

#include "artifact_effect_visitor.h"
#include "streambuf_operators.h"

using namespace t_artifact_prop;

bool t_give_ability::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_ability(*this);
}

t_artifact_effect* t_give_ability::clone() const
{
	return new t_give_ability(*this);
}

t_artifact_effect* t_give_ability::create()
{
	return new t_give_ability;
}

bool t_give_ability::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	m_ability = t_creature_ability(get<unsigned char>(stream));
	return true;
}

bool t_give_ability::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	put<unsigned char>(stream, m_ability);
	return true;
}
