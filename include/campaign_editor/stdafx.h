// The first include of every source of the editor that needs MFC. The sources of its model, the
// objects, events, armies and scripts of a map, need none and do not read it.
//
// Ours, not proven: the file name and the headers of MFC, those of its AppWizard without
// afxdtctl.h, whose controls the editor does not use.
#ifndef STDAFX_H
#define STDAFX_H

#define VC_EXTRALEAN

#define NOMINMAX

#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxcmn.h>

// Ours, not proven: <string> accounts for the initializer of ctype<wchar_t>::id in objects
// that use no standard library types, as in the game's precompiled.h.
#include <string>

// The names of the integers, i8 to u64, for every source file that reads this one.
#include "fixed_ints.h"

// The bought Objective Toolkit: the header of each component that the editor uses. They ask for its
// two libraries, as MFC's do for theirs.
//
// Ours, not proven: the components one by one.
#include "toolkit\ot_dockingwindows.h"
#include "toolkit\ot_listboxedit.h"
#include "toolkit\ot_shortcutbar.h"
#include "toolkit\ot_toolbar.h"
#include "toolkit\ot_wdi.h"

#endif
