// An artifact with its effects and its texts.
//
// Evidence: the constructor (0x005477E0), t_artifact::read (0x00547840) and the copy constructor have the members.
// Which of the first and the last text is the help and which the text for picking the artifact up is a guess.
// The copy constructor is written out: only then does the compiler place it in front of the destructor of
// t_script_has_artifact, where it learns that std::string::_Tidy throws nothing. The original knows that there.
#ifndef ARTIFACT_H
#define ARTIFACT_H

#include <streambuf>
#include <string>
#include <vector>

#include "counted_ptr.h"

class t_artifact_effect;

enum t_artifact_level
{
	k_artifact_level_unknown_0
};

// Where a hero wears an artifact.
// The slots of a hero, then the kinds of slots that only the tables of artifacts name.
enum t_artifact_slot
{
	k_artifact_slot_bow,
	k_artifact_slot_feet,
	k_artifact_slot_head,
	k_artifact_slot_left_ring,
	k_artifact_slot_misc_1,
	k_artifact_slot_misc_2,
	k_artifact_slot_misc_3,
	k_artifact_slot_misc_4,
	k_artifact_slot_neck,
	k_artifact_slot_right_ring,
	k_artifact_slot_left_hand,
	k_artifact_slot_shoulders,
	k_artifact_slot_torso,
	k_artifact_slot_right_hand,
	k_artifact_slot_count,
	k_artifact_slot_invalid = k_artifact_slot_count,
	k_artifact_slot_both_hands,
	k_artifact_slot_backpack,
	k_artifact_slot_potion,
	k_artifact_slot_miscellaneous,
	k_artifact_slot_ring
};

enum t_artifact_type
{
	k_artifact_none = -1,
	k_artifact_type_count = 248
};

class t_artifact_effect_list : public std::vector<t_counted_ptr<t_artifact_effect> >
{
};

class t_artifact
{
public:
	t_artifact();
	t_artifact(t_artifact const& other)
		: m_unknown_0(other.m_unknown_0), m_level(other.m_level), m_icon(other.m_icon), m_effects(other.m_effects),
		  m_help_text(other.m_help_text), m_name(other.m_name), m_name_with_article(other.m_name_with_article),
		  m_pickup_text(other.m_pickup_text)
	{
	}

	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

	t_artifact_type get_icon() const
	{
		return m_icon;
	}

private:
	bool                   m_unknown_0;
	t_artifact_level       m_level;
	t_artifact_type        m_icon; // the kind of the artifact
	t_artifact_effect_list m_effects;
	std::string            m_help_text;
	std::string            m_name;
	std::string            m_name_with_article;
	std::string            m_pickup_text;
};

class t_artifact_list : public std::vector<t_artifact>
{
};

#endif
