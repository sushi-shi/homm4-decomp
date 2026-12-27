// A set of skills.
#ifndef SKILL_SET_H
#define SKILL_SET_H

#include <bitset>
#include <streambuf>

#include "fixed_ints.h"
#include "skill_type.h"

class t_skill_set : public std::bitset<k_skill_type_count>
{
public:
	t_skill_set()
	{
	}
	t_skill_set(std::bitset<k_skill_type_count> const& skills)
		: std::bitset<k_skill_type_count>(skills)
	{
	}

	bool read(std::streambuf& stream);
	bool read_version(std::streambuf& stream, i32 version);
	bool write(std::streambuf& stream) const;
};

// The primary skills, the secondary skills or both, of magic, of might or of both.
t_skill_set const& get_skill_set(bool primary, bool secondary, bool magic, bool might);

#endif
