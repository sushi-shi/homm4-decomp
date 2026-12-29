// An object of the editor's map that may have heroes. The scripts of the map refer to them by their
// names.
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
};

#endif
