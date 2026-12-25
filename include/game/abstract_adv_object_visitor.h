// Gets the actors and the objects that do not move, each with its class.
#ifndef ABSTRACT_ADV_OBJECT_VISITOR_H
#define ABSTRACT_ADV_OBJECT_VISITOR_H

class t_abstract_adv_actor;
class t_abstract_stationary_adv_object;

class t_abstract_adv_object_visitor
{
public:
	virtual ~t_abstract_adv_object_visitor()
	{
	}

	virtual void visit(t_abstract_adv_actor& actor) = 0;
	virtual void visit(t_abstract_adv_actor const& actor) = 0;
	virtual void visit(t_abstract_stationary_adv_object& object) = 0;
	virtual void visit(t_abstract_stationary_adv_object const& object) = 0;
};

#endif
