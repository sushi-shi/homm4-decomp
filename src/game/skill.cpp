#include "precompiled.h"
#include "skill.h"

#include "streambuf_operators.h"
#include "va.h"

VA(0x0084d570, 0x7a)
bool read(std::streambuf& stream, t_skill& skill)
{
	skill.mastery = t_skill_mastery(get<signed char>(stream));
	skill.type = t_skill_type(get<short>(stream));
	return true;
}

VA(0x0084d5f0, 0x79)
bool write(std::streambuf& stream, t_skill const& skill)
{
	put<signed char>(stream, skill.mastery);
	put<short>(stream, skill.type);
	return true;
}
