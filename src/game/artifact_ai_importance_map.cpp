#include "precompiled.h"

#include "artifact_ai_importance_map.h"

#include "streambuf_operators.h"
#include "va.h"

DATA(0x0097b408)
static unsigned short const k_artifact_map_version = 0;

VA(0x005480b0, 0x213)
bool t_artifact_ai_importance_map::read(std::streambuf& stream)
{
	unsigned short version = get<unsigned short>(stream);

	if (version > k_artifact_map_version)
		return false;

	unsigned short count = get<unsigned short>(stream);

	while (count != 0)
	{
		t_artifact_type artifact = t_artifact_type(get<unsigned short>(stream));

		if (artifact < 0 || artifact >= k_artifact_type_count)
			return false;

		t_ai_importance importance = t_ai_importance(get<unsigned char>(stream));

		if (importance < 0 || importance >= k_ai_importance_count)
			return false;
		if (importance == k_ai_importance_normal)
			return false;
		std::pair<iterator, bool> result = insert(value_type(artifact, importance));

		if (!result.second)
			return false;
		count--;
	}
	return true;
}

VA(0x005482d0, 0xfc)
bool t_artifact_ai_importance_map::write(std::streambuf& stream) const
{
	put(stream, k_artifact_map_version);
	put<unsigned short>(stream, size());

	const_iterator i;


	for (i = begin(); i != end(); i++)
	{
		put<unsigned short>(stream, i->first);
		put<unsigned char>(stream, i->second);
	}
	return true;
}
