// Which ways out of a combat the two sides have.
//
// Evidence: partial, and no name is known. t_battlefield holds a pointer to it at 0x470, can_retreat (0x0057A5B0),
// can_surrender (0x0057B1F0) and the town gate (0x0061E6A0) read it.
#ifndef COMBAT_ESCAPE_DATA_H
#define COMBAT_ESCAPE_DATA_H

#include "adv_object_type.h"

enum t_town_gate_status
{
	k_town_gate_possible,
	k_town_gate_not_available,
	k_town_gate_object_prevents, // the object on the adventure map has a text of its own for it
	k_town_gate_town_blocked,
	k_town_gate_town_blocked_by_enemy,
	k_town_gate_towns_too_close,
	k_town_gate_no_town
};

struct t_combat_escape_data
{
	unsigned char               unknown_00[0x60];
	t_qualified_adv_object_type object_type; // of the place of the combat
	unsigned char               unknown_6c[0x84 - 0x60 - sizeof(t_qualified_adv_object_type)];
	t_town_gate_status          town_gate_status[2]; // for the attacker and the defender
};

#endif
