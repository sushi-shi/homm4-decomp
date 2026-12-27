#include "precompiled.h"
#include "skill.h"

#include "streambuf_operators.h"

bool read(std::streambuf& stream, t_skill& skill)
{
	skill.mastery = t_skill_mastery(get<i8>(stream));
	skill.type = t_skill_type(get<i16>(stream));
	return true;
}

bool write(std::streambuf& stream, t_skill const& skill)
{
	put<i8>(stream, skill.mastery);
	put<i16>(stream, skill.type);
	return true;
}
