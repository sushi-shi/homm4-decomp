#include "precompiled.h"

#include "combat_spell_registration.h"

#include <assert.h>
#include <string.h>

#include "va.h"

// The factories are registered before main, in any order, so the table is cleared by whoever needs it first.
static t_spell_factory_base** get_create_functions()
{
	DATA(0x00aae3f0)
	static t_spell_factory_base* s_create_functions[k_spell_count];
	DATA(0x00aae6e0)
	static bool s_is_initialized;

	if (!s_is_initialized)
	{
		memset(s_create_functions, 0, sizeof(s_create_functions));
		s_is_initialized = true;
	}
	return s_create_functions;
}

VA(0x00614220, 0x44)
void t_combat_spell_registration_base::register_spell(t_spell spell, t_spell_factory_base* factory)
{
	assert(get_create_functions()[spell] == 0);
	get_create_functions()[spell] = factory;
}

VA(0x00614270, 0x4c)
void t_combat_spell_registration_base::register_spells(t_spell const* spells, int count, t_spell_factory_base* factory)
{
	while (count-- != 0)
	{
		assert(get_create_functions()[*spells] == 0);
		get_create_functions()[*spells++] = factory;
	}
}

// Null for a spell that cannot be cast in combat.
VA(0x006142c0, 0x3d)
t_combat_spell* create_combat_spell(t_battlefield& battlefield, t_spell spell)
{
	t_spell_factory_base* factory = get_create_functions()[spell];

	if (factory == 0)
		return 0;
	return factory->create(battlefield, spell);
}
