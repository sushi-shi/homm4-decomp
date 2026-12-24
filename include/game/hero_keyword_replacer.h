// Puts the name and the like of a hero in the place of the keywords of a text.
#ifndef HERO_KEYWORD_REPLACER_H
#define HERO_KEYWORD_REPLACER_H

#include "keyword_replacer.h"
#include "spell.h"

#include <string>
#include <vector>

class t_abstract_creature;
class t_abstract_grail_data_source;
class t_artifact;
class t_artifact_list;
class t_creature_array;
class t_hero;

// Knows the heroes, creatures, skills and artifacts that a text can name, too.
class t_hero_keyword_replacer : public t_keyword_replacer
{
public:
	t_hero_keyword_replacer()
	{
		m_hero_count = 0;
		m_artifact_count = 0;
		m_spell_count = 0;
		m_skill_count = 0;
	}

	void add_artifact(t_artifact const& artifact);
	void add_artifacts(t_artifact_list const& artifacts);
	void add_creatures(t_creature_array const& army, bool approximate);
	void add_hero(t_hero const* hero);
	void add_heroes(std::vector<t_hero*> const& heroes);
	void add_skill(t_skill const& skill);
	void add_spell(t_abstract_creature const* caster, t_spell spell, t_abstract_grail_data_source const& grail_data,
	               t_artifact const* artifact);
	void add_spell(t_abstract_creature const* caster, t_spell spell, t_artifact const* artifact);

	virtual void add_material(int amount, t_material material);

private:
	int m_hero_count; // in the lists of the names so far
	int m_artifact_count;
	int m_skill_count;
	int m_spell_count;
};

std::string replace_keywords(std::string const& text, t_artifact const& artifact);
std::string replace_keywords(std::string const& text, t_hero const* hero);
std::string replace_keywords(std::string const& text, std::vector<t_hero*> const& heroes);
std::string replace_keywords(std::string const& text, t_abstract_creature const* caster, t_spell spell,
                             t_abstract_grail_data_source const& grail_data, t_artifact const* artifact);

#endif
