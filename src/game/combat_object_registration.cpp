#include "precompiled.h"

#include "combat_object_registration.h"

#include <assert.h>
#include <string.h>

#include "combat_saveable_object.h"
#include "va.h"

// The factories are registered before main, in any order, so the table is cleared
// by whoever needs it first.
static t_combat_object_factory_base** get_create_functions()
{
	DATA(0x00aa70bc)
	static t_combat_object_factory_base* s_create_functions[k_combat_object_type_count];
	DATA(0x00aa70dc)
	static bool s_is_initialized;

	if (!s_is_initialized)
	{
		memset(s_create_functions, 0, sizeof(s_create_functions));
		s_is_initialized = true;
	}
	return s_create_functions;
}

// Dead in retail (never called).
t_combat_object_factory_base const* get_combat_object_factory(t_combat_object_type type)
{
	return get_create_functions()[type];
}

VA(0x006088b0, 0x44)
void t_combat_object_registration_base::register_object(t_combat_object_type          type,
                                                        t_combat_object_factory_base* factory)
{
	assert(get_create_functions()[type] == 0);
	get_create_functions()[type] = factory;
}

VA(0x00608900, 0x3c)
t_combat_saveable_object* create_combat_object(t_battlefield& battlefield, t_combat_object_type type)
{
	t_combat_object_factory_base* factory = get_create_functions()[type];
	t_combat_saveable_object*     result;

	if (factory == 0)
		return 0;
	result = factory->create(battlefield);
	assert(result->get_object_type() == type);
	return result;
}
