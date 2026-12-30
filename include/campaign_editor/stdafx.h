// The first include of every source of the editor that needs MFC. The sources of its model, the
// objects, events, armies and scripts of a map, need none and do not read it.
//
// Evidence: the compiler numbers what stands in front of a unit's variables, and with MFC the count
// is past 200. A guard with two digits stands behind k_tile_size in .bss, one with three in front
// of it. In editor_campaign, editor_garrisoned_adv_object, editor_ownable_garrisoned_adv_object and
// editor_town they stand behind, and t_editor_adventure_map::read (0x54fdd0) has the original's
// frame only without MFC. In campaign_editor, campaign_doc and all windows with such guards they
// stand in front, and in obstacle_paint_brush_list too (docs/vc6/counters.md).
//
// Chosen, not proven: the file name and the headers of MFC, those of its AppWizard without
// afxdtctl.h, whose controls the editor does not use.
//
// Evidence: the 32-byte object at 0x00637940 holds only the initializer of ctype<wchar_t>::id.
// Like the object of the game's precompiled header it falls in alphabetical order, here between
// standard_c_file and streambuf_operators.
//
// Evidence: the clipboard's reader in map_window (0x005e4ac0) has the original's frame without
// afxdtctl.h and not with it. The number of names in front of a function decides that, modulo 64,
// and 23 of the 64 numbers would do, so it says little by itself (docs/vc6/counters.md).
#ifndef STDAFX_H
#define STDAFX_H

#define VC_EXTRALEAN

// Evidence: the editor's own sources read headers of the game that call
// std::numeric_limits<>::max(), and the headers of Windows would make a macro of it.
#define NOMINMAX

#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxcmn.h>

// Chosen, not proven: <string> accounts for the initializer of ctype<wchar_t>::id in
// objects that use no standard library types, as in the game's precompiled.h.
//
// Evidence: the startup table skips compute_crc, editor_adv_object_visitor (0x544210),
// editor_patroller (0x582160) and object_thumbnail_cache (0x601290). These units need
// neither MFC nor this common header.
#include <string>

// The bought Objective Toolkit: the header of each component that the editor uses. They ask for its
// two libraries, as MFC's do for theirs. Where the headers come from says
// docs/reference/editor-libraries.md.
//
// Chosen, not proven: the components one by one.
//
// Evidence: not secall.h, which reads all of the toolkit. Its compressed files bring a copy of
// zlib.h, and campaign_doc, main_frame and obstacle_brush_customize_page read the game's through
// compressed_filter.h: they do not compile behind it.
//
// Evidence: LINK looked through the toolkit behind the C++ runtime, which <string> asks for, and
// in front of OLDNAMES.LIB, which the first object of the program asks for at its end: the Rich
// header has the toolkit's compiler in front of the one of OLDNAMES.LIB. The Foundation Library's
// objects stand behind the toolkit's, which first name them, so it was looked through before. The
// real headers ask for both in this order.
#include "toolkit\ot_dockingwindows.h"
#include "toolkit\ot_listboxedit.h"
#include "toolkit\ot_shortcutbar.h"
#include "toolkit\ot_toolbar.h"
#include "toolkit\ot_wdi.h"

// Evidence: this one is ours, not the original's.
#include "va.h"

#endif
