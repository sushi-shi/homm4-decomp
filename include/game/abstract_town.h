// What a town of the player and a town in the editor of maps have in common.
//
// Evidence: the type information of the executable has the bases and their places. Members that nothing matched so
// far uses are not described.
#ifndef ABSTRACT_TOWN_H
#define ABSTRACT_TOWN_H

#include "abstract_grail_data_source.h"
#include "creature_array.h"
#include "owned_adv_object.h"
#include "town_type.h"

class t_abstract_town : public t_owned_adv_object, public t_creature_array, public t_abstract_grail_data_source
{
public:
	t_creature_array& get_garrison()
	{
		return *this;
	}
	t_creature_array const& get_garrison() const
	{
		return *this;
	}
	t_town_type get_type() const
	{
		return m_type;
	}

private:
	char        m_unknown_a0[0x78];
	t_town_type m_type;
};

#endif
