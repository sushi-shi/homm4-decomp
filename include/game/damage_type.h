// The kinds of damage that a magic weapon does.
#ifndef DAMAGE_TYPE_H
#define DAMAGE_TYPE_H

// Evidence: get_artifact_damage (0x00725860) adds up five kinds. t_attack::resolve (0x00553440)
// shows 2 as the spell fire aura and 3 as the spell lightning; the thunder hammer has 3. The names
// are ours. No artifact has 1 or 4, no script and no list of the campaign editor names them, and
// get_artifact_damage adds them up like the others.
enum t_damage_type
{
	k_damage_normal, // more of what the hero does anyway: the ring of light, the tiger helm
	k_damage_unknown_1,
	k_damage_fire,
	k_damage_lightning,
	k_damage_unknown_4,
	k_damage_type_count
};

#endif
