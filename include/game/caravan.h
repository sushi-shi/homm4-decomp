// Creatures on their way to a town.
//
// Evidence: the type information has the bases, the constructor (0x005b7990) and read
// (0x005b7f20) the members.
#ifndef CARAVAN_H
#define CARAVAN_H

#include <streambuf>
#include <string>

#include "counted_object.h"
#include "counted_ptr.h"
#include "creature_array.h"

class t_adventure_map;
class t_adventure_object;
class t_town;

int const k_caravan_movement = 3000; // in a day
int const k_caravan_block_size = 200; // by which a buffer with the state of a caravan grows

class t_caravan : public t_counted_object, public t_creature_array
{
public:
	t_caravan(t_adventure_map* map, int arrival_day, t_adventure_object* origin, t_counted_ptr<t_town> destination,
	          int owner_number);

	virtual ~t_caravan()
	{
	}

	virtual t_adventure_map* get_map() const;
	virtual int              get_owner_number() const
	{
		return m_owner_number;
	}

	static unsigned short get_caravan_version();

	bool          add_caravan_to_army(t_creature_array& army); // true if nothing is left
	void          assign_id();
	unsigned long get_id() const
	{
		return m_id;
	}
	int  get_arrival_day() const
	{
		return m_arrival_day;
	}
	t_counted_ptr<t_town> get_destination() const
	{
		return m_destination;
	}
	std::string get_origin_name() const
	{
		return m_origin_name;
	}
	bool has_arrived() const;
	void process_new_day();
	bool read(std::streambuf& stream, unsigned short version);
	bool write(std::streambuf& stream) const;

private:
	int                   m_arrival_day;
	t_counted_ptr<t_town> m_destination;
	unsigned long         m_id;
	t_adventure_map*      m_map;
	std::string           m_origin_name;
	int                   m_owner_number;
}; // SIZE(t_caravan, 0x7c)

#endif
