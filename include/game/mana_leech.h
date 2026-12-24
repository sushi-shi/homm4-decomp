// The ability of a creature that takes spell points from the enemy at the beginning of its turn.
//
// Evidence: partial, only the function that the battlefield calls is declared.
#ifndef MANA_LEECH_H
#define MANA_LEECH_H

class t_battlefield;

bool begin_mana_leech(t_battlefield& battlefield);

#endif
