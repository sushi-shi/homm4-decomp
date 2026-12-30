// A hero in an army on the editor's map. What the maker of the map did not choose, the game
// chooses when the map starts.
//
// Evidence: the type information has the class; its functions do not have their names
// in the editor, so those are ours. The numbers of the skills, the ranks and the
// faces are those of the game.
#ifndef EDITOR_HERO_H
#define EDITOR_HERO_H

#include <bitset>
#include <string>
#include <vector>

#include "ai_importance.h"
#include "artifact_type.h"
#include "editor_abstract_scriptable_hero.h"
#include "editor_army_stack.h"
#include "editor_artifact.h"
#include "hero_class.h"
#include "owned_ptr.h"
#include "skill.h"
#include "spell.h"
#include "static_vector.h"
#include "town_type.h"

// How well a hero masters each skill.
class t_skill_masteries : public t_static_vector<t_skill_mastery, k_skill_type_count>
{
public:
	t_skill_masteries()
		: t_static_vector<t_skill_mastery, k_skill_type_count>(k_mastery_none)
	{
	}
};

extern t_hero_class const k_random_hero_class;

int const k_maximum_hero_level = 40;
int const k_maximum_hero_bonus = 99;

// Whether a hero is a man or a woman.
//
// Evidence: the game has the same enumeration in hero.h, but this header does not read that one:
// five units with it have no copy of k_pi, which hero.h brings, and three of them use the
// values. No unit of the editor reads hero.h. In a header that the game reads, too, import_text
// at 0x54be90 is another function.
enum t_gender
{
	k_gender_unknown = -1, // until the map is ready
	k_gender_female,
	k_gender_male
};

class t_editor_hero : public t_editor_army_stack, public t_editor_abstract_scriptable_hero
{
public:
	// The page calls the first two "Attack Bonus" and "Defense Bonus", and the game adds them to
	// the stats of these names. Only the keys of the texts, damage_label and hit_point_label, say
	// something else.
	enum t_bonus
	{
		k_bonus_attack,
		k_bonus_defense,
		k_bonus_speed,
		k_bonus_spell_points,
		k_bonus_count
	};

	typedef std::bitset<k_spell_count>          t_spell_set;
	typedef t_static_vector<int, k_bonus_count> t_bonuses;

	t_editor_hero(t_hero_class hero_class, t_gender gender);
	t_editor_hero(std::streambuf& stream); // throws t_constructor_failure<t_editor_hero>
	t_editor_hero(t_editor_hero const& other);

	virtual void                               accept(t_editor_army_stack_visitor& visitor);
	virtual void                               accept(t_editor_army_stack_visitor& visitor) const;
	virtual std::auto_ptr<t_editor_army_stack> clone() const;
	virtual void                               export_text(std::ostream& stream) const;
	virtual t_editor_hero_events&              get_events();
	virtual t_editor_hero_events const&        get_events() const;
	virtual bool                               has_text() const;
	virtual void                               import_text(std::istream& stream);

	t_ai_importance get_ai_importance() const
	{
		return m_ai_importance;
	}
	void                     get_alignments(std::bitset<k_town_type_count>& result) const;
	t_editor_artifact const* get_artifact(t_artifact_slot slot) const // NULL for an empty slot
	{
		return m_artifacts[slot].get();
	}
	std::string const& get_biography() const
	{
		return m_biography;
	}
	int get_bonus(t_bonus bonus) const
	{
		return m_bonuses[bonus];
	}
	t_bonuses const& get_bonuses() const
	{
		return m_bonuses;
	}
	t_gender get_gender() const
	{
		return m_gender;
	}
	t_hero_class get_class() const // the one that the hero starts in
	{
		return m_class;
	}
	int get_level() const // or k_hero_level_from_skills
	{
		return m_level;
	}
	std::string const& get_name() const
	{
		return m_name;
	}
	int get_portrait_id() const // or k_random_portrait
	{
		return m_portrait_id;
	}
	t_skill_masteries const* get_skills() const // NULL: those of the class
	{
		return m_skills.get();
	}
	t_spell_set const& get_spells() const
	{
		return m_spells;
	}
	t_editor_hero& operator=(t_editor_hero const& other);
	bool           read(std::streambuf& stream);
	void set_ai_importance(t_ai_importance ai_importance);
	void set_artifact(std::auto_ptr<t_editor_artifact> artifact, t_artifact_slot slot)
	{
		m_artifacts[slot] = artifact;
	}
	std::auto_ptr<t_editor_artifact> remove_artifact(t_artifact_slot slot) // empty if the slot was empty
	{
		return std::auto_ptr<t_editor_artifact>(m_artifacts[slot].release());
	}
	void set_biography(std::string const& biography)
	{
		m_biography = biography;
	}
	void set_bonus(t_bonus bonus, int value)
	{
		m_bonuses[bonus] = value;
	}
	void set_gender(t_gender gender)
	{
		m_gender = gender;
	}
	void set_class(t_hero_class hero_class)
	{
		m_class = hero_class;
	}
	void set_level(int level)
	{
		m_level = level;
	}
	void set_name(std::string const& name)
	{
		m_name = name;
	}
	void set_portrait_id(int portrait_id)
	{
		m_portrait_id = portrait_id;
	}
	void set_skills(std::auto_ptr<t_skill_masteries> skills);
	void set_spells(t_spell_set const& spells)
	{
		m_spells = spells;
	}
	void swap(t_editor_hero& other);
	bool           write(std::streambuf& stream) const;

	friend bool operator==(t_editor_hero const& left, t_editor_hero const& right);

private:
	typedef t_static_vector<t_owned_ptr<t_editor_artifact>, k_artifact_slot_hero_count> t_artifacts;

	// These throw t_streambuf_read_failure, or an error of their own if a number
	// is out of its range.
	void read_artifacts(std::streambuf& stream, int version);
	void read_biography(std::streambuf& stream);
	void read_bonuses(std::streambuf& stream, int version);
	void read_name(std::streambuf& stream);
	void read_skills(std::streambuf& stream, int version);
	void read_spells(std::streambuf& stream, int version);
	void write_artifacts(std::streambuf& stream) const;
	void write_bonuses(std::streambuf& stream) const;
	void write_skills(std::streambuf& stream) const;
	void write_spells(std::streambuf& stream) const;

	t_ai_importance                m_ai_importance;
	std::string                    m_biography;
	t_hero_class                   m_class;
	t_gender                       m_gender;
	std::string                    m_name;
	int                            m_portrait_id;
	int                            m_level;
	t_bonuses                      m_bonuses; // what the hero has more than others
	t_artifacts                    m_artifacts;
	t_owned_ptr<t_skill_masteries> m_skills;
	t_spell_set                    m_spells;
	t_editor_hero_events           m_events;
}; // SIZE(t_editor_hero, 0xb4)

// Whether the text is empty or has more than spaces.
bool is_valid_hero_name(std::string const& name);
bool is_valid_hero_biography(std::string const& biography);

std::vector<t_skill> get_skills(t_skill_masteries const& masteries);

// The class of a hero who starts in that class and has these skills, or none of the
// choice of the map's maker.
t_hero_class get_hero_class(t_hero_class hero_class, t_skill_masteries const* masteries);

#endif
