// An object of the battlefield that goes into a saved game.
#ifndef COMBAT_SAVEABLE_OBJECT_H
#define COMBAT_SAVEABLE_OBJECT_H

#include "combat_object_type.h"
#include "counted_object.h"

class t_combat_reader;
class t_combat_writer;

class t_combat_saveable_object : public t_counted_object
{
public:
	virtual ~t_combat_saveable_object();

	virtual t_combat_object_type get_object_type() const = 0;
	virtual bool                 read(t_combat_reader& reader) = 0;
	virtual bool                 write(t_combat_writer& writer) const = 0;
}; // SIZE(t_combat_saveable_object, 0x8)

#endif
