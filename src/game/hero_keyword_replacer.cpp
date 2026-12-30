#include "precompiled.h"

#include "hero_keyword_replacer.h"

#include "abstract_creature.h"
#include "artifact.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "material_names.h"
#include "replace_keywords.h"
#include "skill.h"
#include "skill_properties.h"
#include "spell_properties.h"

#include <assert.h>

void t_hero_keyword_replacer::add_hero(t_hero const* hero)
{
	m_hero_count++;
	m_replacements["%hero_name"] = hero->get_name(false);
	m_replacements["%hero_level"] = format_string("%i", hero->get_level());
	m_replacements["%hero_class"] = hero->get_class_name();
	m_replacements["%he"] = hero->get_pronoun();
	m_replacements["%him"] = hero->get_accusative_pronoun();
	m_replacements["%his"] = hero->get_possessive_pronoun();
	m_replacements["%himself"] = hero->get_reflexive_pronoun();
	add_to_list("%hero_names", m_hero_count, hero->get_name(false));
}

void t_hero_keyword_replacer::add_heroes(std::vector<t_hero*> const& heroes)
{
	int i;

	for (i = heroes.size() - 1; i >= 0; i--)
		add_hero(heroes[i]);
}

void t_hero_keyword_replacer::add_creatures(t_creature_array const& army, bool approximate)
{
	unsigned int i;

	for (i = t_creature_array::k_size; i-- > 0;)
	{
		if (army[i].get_number() > 0)
		{
			t_creature const* creature = army[i].get_creature();

			if (creature != NULL)
				add_creature(creature->get_number(), creature->get_creature_type(), approximate);
			else
			{
				t_hero const* hero = army[i].get_hero();

				assert(hero != NULL);
				add_hero_to_creature_list(hero->get_name(false));
			}
		}
	}
}

static t_external_string const k_text_creature("creature.hero");
static t_external_string const k_text_creatures("creatures.hero");
static t_external_string const k_text_life("life.hero");
static t_external_string const k_text_lives("lives.hero");

void t_hero_keyword_replacer::add_spell(t_abstract_creature const* caster, t_spell spell,
                                        t_abstract_grail_data_source const& grail_data, t_artifact const* artifact)
{
	std::string     power_text;
	t_creature_type creature = get_summoned_creature(spell);
	int             power = caster->get_spell_power(spell, grail_data, k_whole_stack);

	power_text = format_string("%i", power);
	add_keyword("%power", power_text);
	if (is_summoning(spell) && creature != k_creature_none)
	{
		std::string name = get_creature_name(creature, power, false, false);

		name = power_text + " " + name;
		add_keyword("%creatures", name);
	}
	else if (power == 1)
		add_keyword("%creatures", "1 " + k_text_creature.get());
	else
		add_keyword("%creatures", power_text + " " + k_text_creatures.get());
	if (power == 1)
		add_keyword("%lives", "1 " + k_text_life.get());
	else
		add_keyword("%lives", power_text + " " + k_text_lives.get());
	add_spell(caster, spell, artifact);
}

void t_hero_keyword_replacer::add_spell(t_abstract_creature const* caster, t_spell spell, t_artifact const* artifact)
{
	t_hero const* hero = dynamic_cast<t_hero const*>(caster);
	std::string   name = artifact != NULL ? artifact->get_name(false) : get_spell_name(spell);

	if (hero != NULL)
		add_hero(hero);
	add_keyword("%spell_name", name);
	m_spell_count++;
	add_to_list("%spell_list", m_spell_count, name);
}

void t_hero_keyword_replacer::add_skill(t_skill const& skill)
{
	std::string name = ::get_name(skill);

	add_keyword("%skill_name", name);
	m_skill_count++;
	add_to_list("%skill_list", m_skill_count, name);
}

void t_hero_keyword_replacer::add_artifact(t_artifact const& artifact)
{
	t_replacements::iterator position; // Unused

	m_replacements["%artifact"] = artifact.get_name(false);
	m_replacements["%an_artifact"] = artifact.get_name(true);
	m_artifact_count++;
	add_to_list("%artifact_list", m_artifact_count, artifact.get_name(true));
	add_to_list("%reward_list", m_material_count + m_artifact_count, artifact.get_name(true));
}

void t_hero_keyword_replacer::add_artifacts(t_artifact_list const& artifacts)
{
	int i;

	for (i = artifacts.size() - 1; i >= 0; i--)
		add_artifact(artifacts[i]);
}

void t_hero_keyword_replacer::add_material(int amount, t_material material)
{
	t_keyword_replacer::add_material(amount, material);
	add_to_list("%reward_list", m_material_count + m_artifact_count,
	            format_string("%i ", amount) + get_material_name(material));
}

std::string replace_keywords(std::string const& text, t_hero const* hero)
{
	t_hero_keyword_replacer replacer;

	replacer.add_hero(hero);
	return replacer(text);
}

std::string replace_keywords(std::string const& text, std::vector<t_hero*> const& heroes)
{
	t_hero_keyword_replacer replacer;

	replacer.add_heroes(heroes);
	return replacer(text);
}

std::string replace_keywords(std::string const& text, t_abstract_creature const* caster, t_spell spell,
                             t_abstract_grail_data_source const& grail_data, t_artifact const* artifact)
{
	t_hero_keyword_replacer replacer;

	replacer.add_spell(caster, spell, grail_data, artifact);
	return replacer(text);
}

std::string replace_keywords(std::string const& text, t_artifact const& artifact)
{
	t_hero_keyword_replacer replacer;

	replacer.add_artifact(artifact);
	return replacer(text);
}
