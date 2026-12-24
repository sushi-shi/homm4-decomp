#include "precompiled.h"

#include "scenario_cut_scene_info.h"

#include "enum_operators.h"
#include "streambuf_operators.h"
#include "va.h"

DATA(0x00990c9c)
t_scenario_cut_scene_image_id const      t_scenario_cut_scene_info::k_image_none = k_scenario_cut_scene_image_none;
DATA(0x00990ca0)
t_scenario_cut_scene_voice_over_id const t_scenario_cut_scene_info::k_voice_over_none
	= k_scenario_cut_scene_voice_over_none;

namespace
{
	int const k_oldest_version = 0;
	int const k_current_version = 0;

	template <class t_id>
	struct t_id_count;

	template <>
	struct t_id_count<t_scenario_cut_scene_image_id>
	{
		enum
		{
			k_count = k_scenario_cut_scene_image_count
		};
	};

	template <>
	struct t_id_count<t_scenario_cut_scene_voice_over_id>
	{
		enum
		{
			k_count = k_scenario_cut_scene_voice_over_count
		};
	};

	// An empty keyword and an unknown one stand for no picture or no voice.
	template <class t_id>
	bool read_id(std::streambuf& stream, t_id none, t_id& result)
	{
		std::string keyword;

		if (!read_string16(stream, keyword))
			return false;
		if (keyword.empty())
		{
			result = none;
			return true;
		}

		t_id id;

		for (id = t_id(0); true; enum_incr(id))
		{
			if (id >= t_id_count<t_id>::k_count)
			{
				result = none;
				return true;
			}
			if (get_keyword(id) == keyword)
				break;
		}
		result = id;
		return true;
	}

	bool read_image_id(std::streambuf& stream, t_scenario_cut_scene_image_id& id)
	{
		return read_id(stream, t_scenario_cut_scene_info::k_image_none, id);
	}

	bool read_voice_over_id(std::streambuf& stream, t_scenario_cut_scene_voice_over_id& id)
	{
		return read_id(stream, t_scenario_cut_scene_info::k_voice_over_none, id);
	}
}

VA(0x00816970, 0x9a)
bool t_scenario_cut_scene_info::read(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < k_oldest_version || version > k_current_version)
		return false;
	return read_string16(stream, text) && read_image_id(stream, image_id)
	    && read_voice_over_id(stream, voice_over_id);
}

// A map stores the same as a saved game.
bool t_scenario_cut_scene_info::read_from_map(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < k_oldest_version || version > k_current_version)
		return false;
	return read_string16(stream, text) && read_image_id(stream, image_id)
	    && read_voice_over_id(stream, voice_over_id);
}

VA(0x00816a10, 0x154)
bool t_scenario_cut_scene_info::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_current_version);
	return write_string16(stream, text) && write_string16(stream, get_keyword(image_id))
	    && write_string16(stream, get_keyword(voice_over_id));
}
