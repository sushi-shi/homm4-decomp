// The artifacts that do more when a hero wears all of them. get_combined_effect() has the artifacts
// of each set and what they give together.
#ifndef ARTIFACT_COMBINATION_H
#define ARTIFACT_COMBINATION_H

#include "fixed_ints.h"

enum t_artifact_combination : i32
{
	k_combination_light_and_darkness, // the ring of light and the cloak of darkness
	k_combination_balance,            // of order and chaos
	k_combination_tiger,
	k_combination_music,
	k_combination_archmage
};

#endif
