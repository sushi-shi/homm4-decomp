// Visits one of the seven stacks of an army by its class.
//
// Evidence: the type information has the class, and its table has two functions for each of the two
// classes in the reverse order of their names. The names of the members are ours.
#ifndef EDITOR_ARMY_STACK_VISITOR_H
#define EDITOR_ARMY_STACK_VISITOR_H

class t_editor_creature_stack;
class t_editor_hero;

class t_editor_army_stack_visitor
{
public:
	virtual void visit(t_editor_creature_stack& stack)
	{
		visit(static_cast<t_editor_creature_stack const&>(stack));
	}
	virtual void visit(t_editor_creature_stack const& stack)
	{
	}
	virtual void visit(t_editor_hero& hero)
	{
		visit(static_cast<t_editor_hero const&>(hero));
	}
	virtual void visit(t_editor_hero const& hero)
	{
	}

protected:
	~t_editor_army_stack_visitor()
	{
	}
}; // SIZE(t_editor_army_stack_visitor, 0x4)

#endif
