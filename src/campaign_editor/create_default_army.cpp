// Evidence: the type information has the classes of the factories. The names of the functions and
// of the members are ours.
#include "stdafx.h"

#include "create_default_army.h"

#include <map>
#include <utility>

#include "adv_actor_model_cache.h"
#include "creature_type.h"
#include "editor_army.h"
#include "editor_army_stack.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "enum_operators.h"
#include "hero_class.h"
#include "hero_class_properties.h"
#include "shared_ptr.h"
#include "string_insensitive_compare.h"
#include "town_type.h"

namespace
{
	class t_army_stack_factory
	{
	public:
		virtual ~t_army_stack_factory()
		{
		}

		virtual std::auto_ptr<t_editor_army_stack> create() const = 0;
	};

	class t_creature_stack_factory : public t_army_stack_factory
	{
	public:
		t_creature_stack_factory(t_creature_type type)
			: m_type(type)
		{
		}

		virtual std::auto_ptr<t_editor_army_stack> create() const;

	private:
		t_creature_type m_type;
	};

	class t_hero_factory : public t_army_stack_factory
	{
	public:
		t_hero_factory(t_hero_class hero_class, bool is_male)
			: m_hero_class(hero_class), m_is_male(is_male)
		{
		}

		virtual std::auto_ptr<t_editor_army_stack> create() const;

	private:
		t_hero_class m_hero_class;
		bool         m_is_male;
	};

	class t_random_hero_factory : public t_army_stack_factory
	{
	public:
		virtual std::auto_ptr<t_editor_army_stack> create() const;
	};

	typedef t_shared_ptr<t_army_stack_factory>                              t_factory_ptr;
	typedef std::map<std::string, t_factory_ptr, t_string_insensitive_less> t_factory_map;
}

VA(0x00497220, 0x52)
std::auto_ptr<t_editor_army_stack> t_creature_stack_factory::create() const
{
	return std::auto_ptr<t_editor_army_stack>(new t_editor_creature_stack(m_type, 0));
}

VA(0x004972b0, 0x7a)
std::auto_ptr<t_editor_army_stack> t_hero_factory::create() const
{
	return std::auto_ptr<t_editor_army_stack>(
		new t_editor_hero(m_hero_class, m_is_male ? k_gender_male : k_gender_female));
}

VA(0x00497330, 0x70)
std::auto_ptr<t_editor_army_stack> t_random_hero_factory::create() const
{
	return std::auto_ptr<t_editor_army_stack>(new t_editor_hero(k_random_hero_class, k_gender_unknown));
}

VA(0x00497a60, 0x34)
static std::string get_adv_model_name(t_hero_class hero_class, bool is_male)
{
	return get_adv_model_name(get_alignment(hero_class), is_male, is_spellcaster(hero_class));
}

namespace
{
	// The factory of each model that a creature or a hero has on the map. Several kinds of heroes
	// share a model, and then the first one stands for it.
	VA(0x004973a0, 0x683)
	t_factory_map const& get_factories()
	{
		static t_factory_map factories;
		static bool          is_initialized = false;

		if (!is_initialized)
		{
			t_creature_type type;
			t_hero_class    hero_class;

			for (type = k_creature_air_elemental; type < k_creature_count; enum_incr(type))
			{
				t_factory_ptr factory(new t_creature_stack_factory(type));
				std::string   name;

				map_adv_actor_model_name(get_adv_model_name(type)).swap(name);
				factories.insert(std::make_pair(name, factory));
			}
			for (hero_class = k_hero_class_knight; hero_class < k_hero_class_basic_count; enum_incr(hero_class))
			{
				t_factory_ptr male_factory(new t_hero_factory(hero_class, true));
				t_factory_ptr female_factory(new t_hero_factory(hero_class, false));
				std::string   male_name;

				map_adv_actor_model_name(get_adv_model_name(hero_class, true)).swap(male_name);

				std::string female_name;

				map_adv_actor_model_name(get_adv_model_name(hero_class, false)).swap(female_name);
				factories.insert(std::make_pair(male_name, male_factory));
				factories.insert(std::make_pair(female_name, female_factory));
			}
			factories.insert(t_factory_map::value_type("hero.Random Hero", t_factory_ptr(new t_random_hero_factory)));
			is_initialized = true;
		}
		return factories;
	}
}

// Chosen for the match, not proven: the ship lookup returns on an unknown town inside the loop
// and creates the army after the loop.
VA(0x00497d20, 0x267)
std::auto_ptr<t_editor_army> create_default_army(std::string const& model_name)
{
	static std::string const ship_prefix = "ships.";

	if (string_insensitive_compare(std::string(model_name, 0, ship_prefix.length()), ship_prefix) == 0)
	{
		std::string alignment(model_name, ship_prefix.length(), std::string::npos);
		t_town_type town = k_town_life;

		while (true)
		{
			if (town >= k_town_type_count)
				return std::auto_ptr<t_editor_army>(NULL);
			if (string_insensitive_compare(alignment, k_town_keyword[town]) == 0)
				break;
			enum_incr(town);
		}
		return std::auto_ptr<t_editor_army>(new t_editor_army(town));
	}

	static t_factory_map const&   factories = get_factories();
	t_factory_map::const_iterator iterator  = factories.find(model_name);

	if (iterator == factories.end())
		return std::auto_ptr<t_editor_army>(NULL);

	t_army_stack_factory const& factory = *iterator->second;

	return std::auto_ptr<t_editor_army>(new t_editor_army(factory.create()));
}
