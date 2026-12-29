// The common headers of the editor's own sources.
//
// Chosen, not proven: the file name and common headers follow MFC's AppWizard.
//
// Evidence: the 32-byte object at 0x00637940 holds only the initializer of ctype<wchar_t>::id.
// Like the object of the game's precompiled header it falls in alphabetical order, here between
// standard_c_file and streambuf_operators.
//
// Evidence: AppWizard also writes afxdisp.h and afxdtctl.h. The order of the operands of
// `renderer->get_view_level() >= map.get_num_levels()` in the window of the small map (0x005ff560)
// follows from the number of functions that the headers declare in front, and it is the original's
// with either of the two and not without them. No other function of the editor changes.
#ifndef STDAFX_H
#define STDAFX_H

#define VC_EXTRALEAN

// Evidence: the editor's own sources read headers of the game that call
// std::numeric_limits<>::max(), and the headers of Windows would make a macro of it.
#define NOMINMAX

#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxdtctl.h>
#include <afxcmn.h>

// Chosen, not proven: every object of the editor's own has the initializer of
// ctype<wchar_t>::id, also those that use nothing of the C++ library. <string> gives it, as in
// the game's precompiled.h.
#include <string>

// Evidence: this one is ours, not the original's.
#include "va.h"

#endif
