// Tells whether the installed additions to the game have everything that an object of the map uses.
//
// Evidence: the type information has the class. The names of its members are ours.
#ifndef EXPANSION_VERSION_VISITOR_H
#define EXPANSION_VERSION_VISITOR_H

#include "editor_adv_object_visitor.h"

class t_expansion_version_visitor : public t_editor_adv_object_visitor
{
public:
	bool is_supported(t_editor_adv_object const& object);

	using t_editor_adv_object_visitor::visit;
	virtual bool visit(t_editor_adv_artifact const& object);
	virtual bool visit(t_editor_army const& object);
	virtual bool visit(t_editor_coliseum const& object);
	virtual bool visit(t_editor_conservatory const& object);
	virtual bool visit(t_editor_creature_dwelling const& object);
	virtual bool visit(t_editor_random_conservatory const& object);

private:
	bool m_is_supported;
}; // SIZE(t_expansion_version_visitor, 0x8)

#endif
