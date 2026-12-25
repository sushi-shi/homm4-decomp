// A scene in front of a scenario or after it: a text, a picture and a voice.
#ifndef SCENARIO_CUT_SCENE_INFO_H
#define SCENARIO_CUT_SCENE_INFO_H

#include <streambuf>
#include <string>

#include "scenario_cut_scene_id.h"

class t_scenario_cut_scene_info
{
public:
	static t_scenario_cut_scene_image_id const      k_image_none;
	static t_scenario_cut_scene_voice_over_id const k_voice_over_none;

	t_scenario_cut_scene_info()
		: image_id(k_image_none), voice_over_id(k_voice_over_none)
	{
	}

	t_scenario_cut_scene_image_id get_image_id() const
	{
		return image_id;
	}
	std::string const& get_text() const
	{
		return text;
	}
	t_scenario_cut_scene_voice_over_id get_voice_over_id() const
	{
		return voice_over_id;
	}
	bool read(std::streambuf& stream);
	bool read_from_map(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

	std::string                        text;
	t_scenario_cut_scene_image_id      image_id;
	t_scenario_cut_scene_voice_over_id voice_over_id;
}; // SIZE(t_scenario_cut_scene_info, 0x18)

#endif
