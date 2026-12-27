#include "precompiled.h"

#include "artifact_ai_importance_map.h"

#include "streambuf_operators.h"

static u16 const k_artifact_map_version = 0;

bool t_artifact_ai_importance_map::read(std::streambuf& stream)
{
	u16 version = get<u16>(stream);

	if (version > k_artifact_map_version)
		return false;

	u16 count = get<u16>(stream);

	while (count != 0)
	{
		t_artifact_type artifact = t_artifact_type(get<u16>(stream));

		if (artifact < 0 || artifact >= k_artifact_type_count)
			return false;

		t_ai_importance importance = t_ai_importance(get<u8>(stream));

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

bool t_artifact_ai_importance_map::write(std::streambuf& stream) const
{
	put(stream, k_artifact_map_version);
	put<u16>(stream, size());

	const_iterator i;

	for (i = begin(); i != end(); i++)
	{
		put<u16>(stream, i->first);
		put<u8>(stream, i->second);
	}
	return true;
}
