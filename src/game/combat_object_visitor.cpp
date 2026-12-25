// Visits the objects of the battlefield, each with the function for its class.
#include "precompiled.h"

#include "combat_object_visitor.h"

// Never called.
t_combat_object_visitor::~t_combat_object_visitor()
{
}

// Never called.
void t_combat_object_visitor::visit(t_combat_actor& actor)
{
	visit(static_cast<t_combat_actor const&>(actor));
}

// Never called.
void t_combat_object_visitor::visit(t_combat_actor const&)
{
}

// Never called.
void t_combat_object_visitor::visit(t_stationary_combat_object& object)
{
	visit(static_cast<t_stationary_combat_object const&>(object));
}

// Never called.
void t_combat_object_visitor::visit(t_stationary_combat_object const&)
{
}
