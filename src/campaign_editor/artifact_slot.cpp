#include "stdafx.h"

#include "artifact_slot.h"

#include "campaign_editor_strings.h"

VA(0x004544f0, 0x130)
std::string get_artifact_slot_name(t_artifact_slot slot)
{
	static t_external_string const* const k_names[k_artifact_slot_hero_count] = {
		&k_artifact_slot_bow_str,
		&k_artifact_slot_feet_str,
		&k_artifact_slot_head_str,
		&k_artifact_slot_left_ring_str,
		&k_artifact_slot_misc_1_str,
		&k_artifact_slot_misc_2_str,
		&k_artifact_slot_misc_3_str,
		&k_artifact_slot_misc_4_str,
		&k_artifact_slot_neck_str,
		&k_artifact_slot_right_ring_str,
		&k_artifact_slot_shield_str,
		&k_artifact_slot_shoulders_str,
		&k_artifact_slot_torso_str,
		&k_artifact_slot_weapon_str,
	};

	return *k_names[slot];
}

VA(0x00454620, 0x2b4)
t_artifact_slot_set get_hero_slots(t_artifact_slot slot)
{
	static t_artifact_slot_set const k_slots[k_artifact_slot_keyword_count] = {
		1 << k_artifact_slot_bow,
		1 << k_artifact_slot_feet,
		1 << k_artifact_slot_head,
		1 << k_artifact_slot_left_ring,
		1 << k_artifact_slot_misc_1,
		1 << k_artifact_slot_misc_2,
		1 << k_artifact_slot_misc_3,
		1 << k_artifact_slot_misc_4,
		1 << k_artifact_slot_neck,
		1 << k_artifact_slot_right_ring,
		1 << k_artifact_slot_left_hand,
		1 << k_artifact_slot_shoulders,
		1 << k_artifact_slot_torso,
		1 << k_artifact_slot_right_hand,
		0, // invalid
		1 << k_artifact_slot_right_hand, // both hands
		0, // backpack
		0, // potion
		(1 << k_artifact_slot_misc_1) | (1 << k_artifact_slot_misc_2) | (1 << k_artifact_slot_misc_3)
			| (1 << k_artifact_slot_misc_4),
		(1 << k_artifact_slot_left_ring) | (1 << k_artifact_slot_right_ring),
	};

	return k_slots[slot];
}
