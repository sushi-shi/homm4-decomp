// An object of the editor's map that may have heroes. The scripts of the map refer to them by their
// names.
//
// Evidence: the type information has the class, whose table has one function. The name of the
// function is ours, as in editor_script_enumeration_client.h.
#ifndef EDITOR_HERO_HOLDER_H
#define EDITOR_HERO_HOLDER_H

class t_editor_hero_name_enumeration_client;

class t_editor_hero_holder
{
public:
	virtual void enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const = 0; // without the empty ones

protected:
	~t_editor_hero_holder()
	{
	}
}; // SIZE(t_editor_hero_holder, 0x4)

#endif
