// The slots of a hero for the editor: their names, and which of them take an artifact.
//
// Evidence: the object stands between artifact_set and bad_type_dialog. The name of the file and
// those of the functions are ours.
#ifndef ARTIFACT_SLOT_H
#define ARTIFACT_SLOT_H

#include <bitset>
#include <string>

#include "artifact_type.h"

typedef std::bitset<k_artifact_slot_hero_count> t_artifact_slot_set;

std::string         get_artifact_slot_name(t_artifact_slot slot);
t_artifact_slot_set get_hero_slots(t_artifact_slot slot); // of the kind that the tables of artifacts name

#endif
