#include "precompiled.h"
#include "skill.h"

#include "streambuf_operators.h"

bool read(std::streambuf& stream, t_skill& skill)
{
	skill.mastery = t_skill_mastery(get<signed char>(stream));
	skill.type = t_skill_type(get<short>(stream));
	return true;
}

bool write(std::streambuf& stream, t_skill const& skill)
{
	put<signed char>(stream, skill.mastery);
	put<short>(stream, skill.type);
	return true;
}
