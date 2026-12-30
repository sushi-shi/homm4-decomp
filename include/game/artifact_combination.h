// The artifacts that do more when a hero wears all of them. get_combined_effect() has the artifacts
// of each set and what they give together.
//
// Evidence: the numbers stand in retail in the cases of get_combined_effect() at 0x661d10 and in
// t_combined_effect::read() at 0x54aa20. The names are ours, after the artifacts and the texts of
// the game about them.
#ifndef ARTIFACT_COMBINATION_H
#define ARTIFACT_COMBINATION_H

enum t_artifact_combination
{
	k_combination_light_and_darkness, // the ring of light and the cloak of darkness
	k_combination_balance,            // of order and chaos
	k_combination_tiger,
	k_combination_music,
	k_combination_archmage
};

#endif
