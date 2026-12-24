// What things are worth to the computer player. This header has only what the units matched so far use.
#ifndef AI_VALUE_H
#define AI_VALUE_H

extern float const k_ai_value_of_experience; // of one point

float ai_bonus_for_luck(int luck);
float ai_bonus_for_morale(int morale);

#endif
