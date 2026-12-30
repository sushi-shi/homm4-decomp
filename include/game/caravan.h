// Creatures on their way to a town.
#ifndef CARAVAN_H
#define CARAVAN_H

#include <streambuf>
#include <string>

#include "fixed_ints.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "creature_array.h"

class t_adventure_map;
class t_adventure_object;
class t_town;

i32 const k_caravan_movement = 3000; // in a day
i32 const k_caravan_block_size = 200; // by which a buffer with the state of a caravan grows

class t_caravan : public t_counted_object, public t_creature_array
{
public:
	t_caravan(t_adventure_map* map, i32 arrival_day, t_adventure_object* origin, t_counted_ptr<t_town> destination,
           i32 owner_number);

	virtual ~t_caravan()
	{
	}

	virtual t_adventure_map* get_map() const;
	virtual i32              get_owner_number() const
	{
		return m_owner_number;
	}

	static u16 get_caravan_version();

	bool          add_caravan_to_army(t_creature_array& army); // true if nothing is left
	void          assign_id();
	u32 get_id() const
	{
		return m_id;
	}
	i32  get_arrival_day() const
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
	bool read(std::streambuf& stream, u16 version);
	bool write(std::streambuf& stream) const;

private:
	i32                   m_arrival_day;
	t_counted_ptr<t_town> m_destination;
	u32         m_id;
	t_adventure_map*      m_map;
	std::string           m_origin_name;
	i32                   m_owner_number;
};

#endif
