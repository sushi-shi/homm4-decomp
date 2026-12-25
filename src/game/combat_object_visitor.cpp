// Visits the objects of the battlefield, each with the function for its class.
//
// Evidence: the debug build has the five functions here, with these sizes and calls. Nothing in the
// game uses the class, so the linker left out all of them. t_campaign_file_header_visitor has the
// same form.
#include "precompiled.h"

#include "combat_object_visitor.h"

// Dead in retail (never called).
t_combat_object_visitor::~t_combat_object_visitor()
{
}

// Dead in retail (never called).
void t_combat_object_visitor::visit(t_combat_actor& actor)
{
	visit(static_cast<t_combat_actor const&>(actor));
}

// Dead in retail (never called).
void t_combat_object_visitor::visit(t_combat_actor const&)
{
}

// Dead in retail (never called).
void t_combat_object_visitor::visit(t_stationary_combat_object& object)
{
	visit(static_cast<t_stationary_combat_object const&>(object));
}

// Dead in retail (never called).
void t_combat_object_visitor::visit(t_stationary_combat_object const&)
{
}
