// The cells around a creature that it threatens.
#ifndef THREAT_FOOTPRINT_H
#define THREAT_FOOTPRINT_H

#include <vector>

#include "fixed_ints.h"
#include "combat_footprint.h"
#include "direction.h"

class t_threat_footprint : public t_combat_footprint
{
public:
	// The arc is in degrees, with the direction in its middle.
	t_threat_footprint(i32 size, t_direction direction, i32 arc);

	t_direction const* get_angles() const
	{
		return m_angles.begin();
	}

private:
	std::vector<t_direction> m_angles; // the direction to each cell, k_direction_count for one without threat
	i32                      m_arc;       // Never read, like the next one
	t_direction              m_direction; // Never read
};

t_threat_footprint const& get_threat_footprint(i32 size, t_direction direction, i32 arc);

#endif
