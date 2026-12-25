// The artifacts that a map makes more or less important for the computer players.
#ifndef ARTIFACT_AI_IMPORTANCE_MAP_H
#define ARTIFACT_AI_IMPORTANCE_MAP_H

#include <map>
#include <streambuf>

#include "ai_importance.h"
#include "artifact_type.h"

// It has no artifacts of normal importance.
class t_artifact_ai_importance_map : public std::map<t_artifact_type, t_ai_importance>
{
public:
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

#endif
