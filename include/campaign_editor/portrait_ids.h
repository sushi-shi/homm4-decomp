#ifndef PORTRAIT_IDS_H
#define PORTRAIT_IDS_H

#include <vector>

#include "hero_class.h"

// The faces of the heroes that the game has for a class, those of the men or of the women.
//
// Evidence: the object stands between portrait_control and profile. The names of the file and of
// the function are ours.
std::vector<int> const& get_portrait_ids(t_hero_class hero_class, bool is_male);

#endif
