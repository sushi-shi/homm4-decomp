// The kinds of damage that a magic weapon does.
#ifndef DAMAGE_TYPE_H
#define DAMAGE_TYPE_H

enum t_damage_type : int
{
	k_damage_normal, // more of what the hero does anyway: the ring of light, the tiger helm
	k_damage_unknown_1,
	k_damage_fire,
	k_damage_lightning,
	k_damage_unknown_4,
	k_damage_type_count
};

#endif
