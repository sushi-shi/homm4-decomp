// The names of the artifacts, of their levels and of their slots in the files of the game.
#ifndef ARTIFACT_KEYWORD_H
#define ARTIFACT_KEYWORD_H

#include <string>

#include "artifact_type.h"

char const* get_keyword(t_artifact_slot slot);
char const* get_keyword(t_artifact_type type);
char const* get_keyword(t_artifact_level level);

// -1 if there is no such keyword. Case does not matter.
t_artifact_slot  get_artifact_slot(std::string keyword);
t_artifact_type  get_artifact_type(std::string keyword);
t_artifact_level get_artifact_level(std::string keyword);

#endif
