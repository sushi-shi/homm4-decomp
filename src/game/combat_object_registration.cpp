#include "precompiled.h"

#include "combat_object_registration.h"

#include <assert.h>
#include <string.h>

#include "combat_saveable_object.h"

// The factories are registered before main, in any order, so the table is cleared
// by whoever needs it first.
static t_combat_object_factory_base** get_create_functions()
{
	static t_combat_object_factory_base* s_create_functions[k_combat_object_type_count];
	static bool s_is_initialized;

	if (!s_is_initialized)
	{
		memset(s_create_functions, 0, sizeof(s_create_functions));
		s_is_initialized = true;
	}
	return s_create_functions;
}

// Never called.
t_combat_object_factory_base const* get_combat_object_factory(t_combat_object_type type)
{
	return get_create_functions()[type];
}

void t_combat_object_registration_base::register_object(t_combat_object_type          type,
                                                        t_combat_object_factory_base* factory)
{
	assert(get_create_functions()[type] == NULL);
	get_create_functions()[type] = factory;
}

t_combat_saveable_object* create_combat_object(t_battlefield& battlefield, t_combat_object_type type)
{
	t_combat_object_factory_base* factory = get_create_functions()[type];
	t_combat_saveable_object*     result;

	if (factory == NULL)
		return NULL;
	result = factory->create(battlefield);
	assert(result->get_object_type() == type);
	return result;
}
