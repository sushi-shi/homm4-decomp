// Which addition to the game is installed.
#ifndef INSTALLED_EXPANSION_H
#define INSTALLED_EXPANSION_H

#include "expansion_version.h"

class t_external_string;

// A t_expansion_version, and in this program always k_winds_of_war.
//
// Evidence: 0x00435c80, whose body several functions share, and what its callers do
// with it. expansion_version.h says why it is an int.
int get_installed_expansion();

// The text "x2_required_error".
extern t_external_string const k_text_x2_required_error;

#endif
