// The first include of every source file: the headers of the precompiled header.
#ifndef PRECOMPILED_H
#define PRECOMPILED_H

// Ours, not proven: <stddef.h>.
#include <stddef.h>
#ifndef _DEBUG
#include <string>
// Ours, not proven: <map> and <vector>.
#include <map>
#include <vector>
#endif

// The names of the integers, i8 to u64, for every source file.
#include "fixed_ints.h"

#endif
