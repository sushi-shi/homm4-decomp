#include "precompiled.h"

#include "skill_set.h"

#include "enum_operators.h"
#include "skill_properties.h"
#include "streambuf_bitset.h"
#include "va.h"

int const k_skill_set_version = 0;

static bool is_skill_of_type(t_skill_type skill, bool primary, bool secondary, bool magic, bool might)
{
	if (is_primary_skill(skill))
	{
		if (!primary)
			return false;
	}
	else
	{
		if (!secondary)
			return false;
	}
	if (is_magic_skill(skill))
	{
		if (!magic)
			return false;
	}
	else
	{
		if (!might)
			return false;
	}
	return true;
}

VA(0x00857cf0, 0x1b8)
t_skill_set const& get_skill_set(bool primary, bool secondary, bool magic, bool might)
{
	DATA(0x00ac6fd8)
	static t_skill_set s_sets[2][2][2][2];

	// Retail bug: this is not static, so the sets are made again with each call.
	bool initialized = false;

	int primary_index;
	int secondary_index;
	int magic_index;
	int might_index;

	if (!initialized)
	{
		for (primary_index = 0; primary_index < 2; primary_index++)
		{
			for (secondary_index = 0; secondary_index < 2; secondary_index++)
			{
				for (magic_index = 0; magic_index < 2; magic_index++)
				{
					for (might_index = 0; might_index < 2; might_index++)
					{
						t_skill_type skill;

						for (skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
							s_sets[primary_index][secondary_index][magic_index][might_index][skill]
								= is_skill_of_type(skill, primary_index != 0, secondary_index != 0,
							                                magic_index != 0, might_index != 0);
					}
				}
			}
		}
		initialized = true;
	}
	return s_sets[primary][secondary][magic][might];
}

bool t_skill_set::read_version(std::streambuf& stream, int version)
{
	if (version < 0 || version > k_skill_set_version)
		return false;
	*this = get_bitset<k_skill_type_count>(stream);
	return true;
}

VA(0x00857ec0, 0xf4)
bool t_skill_set::read(std::streambuf& stream)
{
	unsigned char version = get<unsigned char>(stream);

	return read_version(stream, version);
}

VA(0x00857fc0, 0xbc)
bool t_skill_set::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, k_skill_set_version);
	put_bitset(stream, *this);
	return true;
}
