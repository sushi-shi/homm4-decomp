// Gets the actors and the objects of the battlefield that do not move, each with its class. Whoever
// changes nothing overrides only the functions for constant objects: the other two pass on to them.
//
// Dead in retail (never used): no class of the game derives from it.
#ifndef COMBAT_OBJECT_VISITOR_H
#define COMBAT_OBJECT_VISITOR_H

class t_combat_actor;
class t_stationary_combat_object;

class t_combat_object_visitor
{
public:
	virtual ~t_combat_object_visitor();

	virtual void visit(t_combat_actor& actor);
	virtual void visit(t_combat_actor const& actor);
	virtual void visit(t_stationary_combat_object& object);
	virtual void visit(t_stationary_combat_object const& object);
};

#endif
