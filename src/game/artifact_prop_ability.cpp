#include "precompiled.h"

#include "artifact_prop_ability.h"

#include "artifact_effect_visitor.h"
#include "streambuf_operators.h"
#include "va.h"

using namespace t_artifact_prop;

VA(0x0054fb40, 0xf)
bool t_give_ability::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_ability(*this);
}

VA(0x0054fb50, 0x42)
t_artifact_effect* t_give_ability::clone() const
{
	return new t_give_ability(*this);
}

VA(0x0054fba0, 0x23)
t_artifact_effect* t_give_ability::create()
{
	return new t_give_ability;
}

VA(0x0054fbd0, 0x5e)
bool t_give_ability::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	m_ability = t_creature_ability(get<unsigned char>(stream));
	return true;
}

VA(0x0054fc30, 0x59)
bool t_give_ability::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	put<unsigned char>(stream, m_ability);
	return true;
}
