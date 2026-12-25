// A spell that an artifact protects from, and the name of the artifact for the message.
#ifndef ARTIFACT_SPELL_IMMUNITY_H
#define ARTIFACT_SPELL_IMMUNITY_H

#include <string>

#include "spell.h"

struct t_artifact_spell_immunity
{
	t_spell     spell;
	std::string artifact_name;
}; // SIZE(t_artifact_spell_immunity, 0x14)

#endif
