#include "precompiled.h"

#include "combat_spell_registration.h"

#include <assert.h>
#include <string.h>

// The factories are registered before main, in any order, so the table is cleared
// by whoever needs it first.
static t_spell_factory_base** get_create_functions()
{
	static t_spell_factory_base* s_create_functions[k_spell_count];
	static bool s_is_initialized;

	if (!s_is_initialized)
	{
		memset(s_create_functions, 0, sizeof(s_create_functions));
		s_is_initialized = true;
	}
	return s_create_functions;
}

void t_combat_spell_registration_base::register_spell(t_spell spell, t_spell_factory_base* factory)
{
	assert(get_create_functions()[spell] == NULL);
	get_create_functions()[spell] = factory;
}

void t_combat_spell_registration_base::register_spells(t_spell const* spells, i32 count, t_spell_factory_base* factory)
{
	while (count--)
	{
		assert(get_create_functions()[*spells] == NULL);
		get_create_functions()[*spells++] = factory;
	}
}

// Null for a spell that cannot be cast in combat.
t_combat_spell* create_combat_spell(t_battlefield& battlefield, t_spell spell)
{
	t_spell_factory_base* factory = get_create_functions()[spell];

	if (factory == NULL)
		return NULL;
	return factory->create(battlefield, spell);
}
