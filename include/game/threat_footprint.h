// The cells around a creature that it threatens.
//
// Evidence: partial, only what other units ask for. mark_multi_headed_attacks (0x0050FA80) gives it to a function for a
// t_combat_footprint.
#ifndef THREAT_FOOTPRINT_H
#define THREAT_FOOTPRINT_H

#include <vector>

#include "combat_footprint.h"
#include "direction.h"

class t_threat_footprint : public t_combat_footprint
{
public:
	t_threat_footprint(int size, t_direction direction, int arc);

	t_direction const* get_angles() const
	{
		return m_angles.begin();
	}

private:
	std::vector<t_direction> m_angles;
};

t_threat_footprint const& get_threat_footprint(int size, t_direction direction, int arc);

#endif
