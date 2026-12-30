#include "va.h"

#include "get_editor_army_stack_description.h"

#include "campaign_editor_strings.h"
#include "creature_traits.h"
#include "default_heroes.h"
#include "editor_army_stack.h"
#include "editor_army_stack_visitor.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "hero_class_properties.h"
#include "hero_ids.h"
#include "replace_keywords.h"

// Evidence: the class t_description_getter is in the type information. All other names are ours.
namespace
{
	VA(0x005c2e10, 0x25b)
	void add_artifact_count(std::string& description, int count)
	{
		if (count <= 0)
			return;

		std::string artifacts;

		if (count == 1)
			artifacts = k_one_artifact_str;
		else
			format_string(k_multiple_artifacts_fmt_str, count).swap(artifacts);
		replace_keywords(k_creatures_with_artifacts_fmt_str, "%creatures", description, "%artifacts", artifacts).swap(description);
	}

	VA(0x005c3070, 0x7d)
	int get_level(t_editor_hero const& hero)
	{
		if (hero.get_level() != k_hero_level_from_skills)
			return hero.get_level();
		if (hero.get_skills() != NULL)
			return compute_default_experience_level(hero.get_class(), get_skills(*hero.get_skills()));
		return 1;
	}

	int get_equipped_artifact_count(t_editor_hero const& hero)
	{
		int count = 0;

		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
			if (hero.get_artifact(slot) != NULL)
				count++;
		return count;
	}

	class t_description_getter : private t_editor_army_stack_visitor
	{
	public:
		std::string get_description(t_editor_army_stack const& stack);

		virtual void visit(t_editor_creature_stack const& stack);
		virtual void visit(t_editor_hero const& hero);

	private:
		std::string m_description;
	}; // SIZE(t_description_getter, 0x14)

	VA(0x005c30f0, 0x1ab)
	std::string t_description_getter::get_description(t_editor_army_stack const& stack)
	{
		m_description.erase();
		stack.accept(*this);
		return m_description;
	}

	VA(0x005c32a0, 0x196)
	void t_description_getter::visit(t_editor_creature_stack const& stack)
	{
		std::string     description;
		t_creature_type type = stack.get_creature_type();
		int             count = stack.get_quantity();

		// A stack without a fixed count uses the plural name alone.
		if (count == 0)
			get_creature_name(type, 2, false, false).swap(description);
		else
		{
			format_string("%i ", count).swap(description);
			description += get_creature_name(type, count, false, false);
		}
		add_artifact_count(description, stack.get_artifact_count());
		m_description.swap(description);
	}

	VA(0x005c3440, 0x5ce)
	void t_description_getter::visit(t_editor_hero const& hero)
	{
		std::string  description;
		t_hero_class hero_class = get_hero_class(hero.get_class(), hero.get_skills());

		if (hero_class == k_random_hero_class)
			description = k_hero_str;
		else
			get_class_name(hero_class).swap(description);

		t_gender gender = hero.get_gender();

		if (gender != k_gender_unknown)
		{
			std::string sex;

			if (gender == k_gender_male)
				sex = k_male_str;
			else
				sex = k_female_str;
			replace_keywords(k_sexed_hero_fmt_str, "%sex", sex, "%hero_class", description).swap(description);
		}
		replace_keywords(k_leveled_hero_fmt_str, "%level", format_string(k_hero_level_fmt_str, get_level(hero)), "%hero_class",
		                 description)
			.swap(description);

		std::string name = hero.get_name();

		if (name.empty() && hero.get_portrait_id() != k_random_portrait)
			get_default_name(get_default_biography_id_from_portrait_id(hero.get_portrait_id())).swap(name);
		if (!name.empty())
			replace_keywords(k_named_hero_fmt_str, "%name", name, "%hero_class", description).swap(description);
		add_artifact_count(description, hero.get_artifact_count() + get_equipped_artifact_count(hero));
		m_description.swap(description);
	}
}

VA(0x005c3a10, 0x96)
std::string get_editor_army_stack_description(t_editor_army_stack const& stack)
{
	t_description_getter getter;

	return getter.get_description(stack);
}
