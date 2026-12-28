// The scene in front of a map or after it, as the campaign editor changes it: a text, a picture
// and a voice.
//
// Evidence: the type information has the name of the class and of its exception. The names of the
// members and functions are ours, after the game's t_scenario_cut_scene_info.
#ifndef EDITOR_SCENARIO_CUT_SCENE_INFO_H
#define EDITOR_SCENARIO_CUT_SCENE_INFO_H

#include <exception>
#include <iosfwd>
#include <streambuf>
#include <string>

#include "scenario_cut_scene_id.h"

class t_editor_scenario_cut_scene_info
{
public:
	class t_read_failure : public std::exception
	{
	};

	t_editor_scenario_cut_scene_info(std::string const& text, t_scenario_cut_scene_image_id image_id,
	                                 t_scenario_cut_scene_voice_over_id voice_over_id)
		: m_text(text), m_image_id(image_id), m_voice_over_id(voice_over_id)
	{
	}
	explicit t_editor_scenario_cut_scene_info(std::streambuf& stream); // throws t_read_failure

	void                          export_text(std::ostream& stream) const;
	t_scenario_cut_scene_image_id get_image_id() const
	{
		return m_image_id;
	}
	std::string const& get_text() const
	{
		return m_text;
	}
	t_scenario_cut_scene_voice_over_id get_voice_over_id() const
	{
		return m_voice_over_id;
	}
	bool has_text() const;
	void import_text(std::istream& stream);
	bool write(std::streambuf& stream) const;

private:
	std::string                        m_text;
	t_scenario_cut_scene_image_id      m_image_id;
	t_scenario_cut_scene_voice_over_id m_voice_over_id;
}; // SIZE(t_editor_scenario_cut_scene_info, 0x18)

bool operator==(t_editor_scenario_cut_scene_info const& left, t_editor_scenario_cut_scene_info const& right);

// Chosen for the match, not proven: the page that changes the scene has one more inline function
// where it compares.
inline bool operator!=(t_editor_scenario_cut_scene_info const& left, t_editor_scenario_cut_scene_info const& right)
{
	return !(left == right);
}

// What the lists of the editor call them.
std::string const& get_name(t_scenario_cut_scene_image_id id);
std::string const& get_name(t_scenario_cut_scene_voice_over_id id);

#endif
