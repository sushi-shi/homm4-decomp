// The cells around a creature that it threatens.
//
// Evidence: partial, only what combat_creature asks for.
#ifndef THREAT_FOOTPRINT_H
#define THREAT_FOOTPRINT_H

#include "direction.h"

class t_threat_footprint;

t_threat_footprint const& get_threat_footprint(int size, t_direction direction, int arc);

#endif
