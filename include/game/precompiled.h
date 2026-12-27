// The first include of every source file: the headers of the precompiled header.
#ifndef PRECOMPILED_H
#define PRECOMPILED_H

// Ours, not proven: <stddef.h>. <string> reads it anyway, so it brings no name.
#include <stddef.h>
#ifndef _DEBUG
#include <string>
#endif

#endif
