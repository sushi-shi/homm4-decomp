// Creatures on their way to a town or to an army.
//
// Evidence: what the players and the towns use. read (0x005b7f20) has the members.
#ifndef CARAVAN_H
#define CARAVAN_H

#include "counted_object.h"
#include "counted_ptr.h"
#include "creature_array.h"

class t_adventure_map;
class t_town;

class t_caravan : public t_counted_object, public t_creature_array
{
public:
	int get_arrival_day() const
	{
		return m_arrival_day;
	}
	t_counted_ptr<t_town> get_destination() const
	{
		return m_destination;
	}
	std::string get_origin_name() const;
	bool        has_arrived() const;

private:
	int                   m_arrival_day;
	t_counted_ptr<t_town> m_destination;
	char                  m_unknown_58[4];
	t_adventure_map*      m_map;
	char                  m_unknown_60[0x10];
	int                   m_unknown_70;
};

#endif
