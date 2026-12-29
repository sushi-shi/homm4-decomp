#ifndef PORTRAIT_IDS_H
#define PORTRAIT_IDS_H

#include <vector>

#include "fixed_ints.h"
#include "hero_class.h"

// The faces of the heroes that the game has for a class, those of the men or of the women.
std::vector<i32> const& get_portrait_ids(t_hero_class hero_class, bool is_male);

#endif
