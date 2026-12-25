// An artifact with its effects and its texts.
//
// Evidence: t_artifact::read (0x00547840) and the copy constructor have the members, set_effects, set_help_text,
// set_name and set_name_with_article name them. That the last text is the one for picking the artifact up is a guess.
// The copy constructor is written out: only then does the compiler place it in front of the destructor of
// t_script_has_artifact, where it learns that std::string::_Tidy throws nothing. The original knows that there.
#ifndef ARTIFACT_H
#define ARTIFACT_H

#include <streambuf>
#include <string>
#include <vector>

#include "artifact_effect.h"
#include "artifact_effect_visitor.h"
#include "artifact_type.h"
#include "counted_ptr.h"

class t_artifact
{
public:
	t_artifact();
	t_artifact(t_artifact const& other)
		: m_is_combined(other.m_is_combined), m_level(other.m_level), m_icon(other.m_icon), m_effects(other.m_effects),
		  m_help_text(other.m_help_text), m_name(other.m_name), m_name_with_article(other.m_name_with_article),
		  m_pickup_text(other.m_pickup_text)
	{
	}

	// The visitor gets each effect. True if it ended the visit.
	bool            accept(t_artifact_effect_visitor& visitor) const;
	t_artifact_effect_list const& get_effects() const
	{
		return m_effects;
	}
	bool            is_combined() const
	{
		return m_is_combined;
	}
	bool            has_effect(t_artifact_effect_type type) const;
	bool            is_potion() const;
	bool            is_wand() const
	{
		return m_icon >= k_artifact_wand_of_animate_dead && m_icon <= k_artifact_wand_of_weakness;
	}
	std::string     get_name(bool with_article) const
	{
		if (with_article)
			return m_name_with_article;
		return m_name;
	}
	t_artifact_slot get_slot() const; // k_artifact_slot_none for no artifact

	// False if the version or the artifact is unknown. Files from before the versions begin with the artifact.
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

	// Evidence: inline in the debug build of 2002, which has no m_is_combined.
	void set_effects(t_artifact_effect_list const& effects);
	void set_help_text(std::string text)
	{
		m_help_text = text;
	}
	void set_name(std::string name)
	{
		m_name = name;
	}
	void set_name_with_article(std::string name)
	{
		m_name_with_article = name;
	}

	void set_icon(t_artifact_type icon)
	{
		m_icon = icon;
	}
	void set_level(t_artifact_level level)
	{
		m_level = level;
	}
	void set_pickup_text(std::string const& text)
	{
		m_pickup_text = text;
	}

	std::string get_help_text() const
	{
		return m_help_text;
	}
	std::string get_pickup_text() const
	{
		return m_pickup_text;
	}
	t_artifact_level get_level() const
	{
		return m_level;
	}
	t_artifact_type get_icon() const
	{
		return m_icon;
	}

private:
	bool                   m_is_combined; // one of its effects is a combined effect, so it belongs to a set
	t_artifact_level       m_level;
	t_artifact_type        m_icon; // the kind of the artifact
	t_artifact_effect_list m_effects;
	std::string            m_help_text;
	std::string            m_name;
	std::string            m_name_with_article;
	std::string            m_pickup_text;
};

inline bool t_artifact::accept(t_artifact_effect_visitor& visitor) const
{
	if (m_effects.empty())
		return false;

	int i = 0;
	int count = m_effects.size();

	visitor.set_artifact(this);
	while (i < count)
	{
		if (m_effects[i]->accept(visitor))
			return true;
		i++;
	}
	return false;
}

class t_artifact_list : public std::vector<t_artifact>
{
};

#endif
