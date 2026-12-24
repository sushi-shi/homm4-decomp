// What things are worth to the computer player. This header has only what the units matched so far use.
#ifndef AI_VALUE_H
#define AI_VALUE_H

class t_creature_array;

extern float const k_ai_value_of_experience; // of one point

float ai_bonus_for_luck(int luck);
float ai_bonus_for_morale(int morale);

// How much more the creatures of an army are worth with its heroes, 0 for as much as without them.
float ai_bonus_for_generalship_skills(t_creature_array const* army, bool including_dead);

#endif
