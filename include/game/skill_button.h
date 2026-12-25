// Buttons with the icon of a skill in a frame, and such an icon without a button.
#ifndef SKILL_BUTTON_H
#define SKILL_BUTTON_H

#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "cached_ptr.h"
#include "screen_point.h"
#include "skill.h"

#include <string>

class t_button;
class t_window;

extern t_bitmap_group_cache const k_skill_frames;

// The frames have the layers released, pressed, highlighted and icon; the last one shows where the
// icon goes.
void create_frame_button(t_button* button, t_cached_ptr<t_bitmap_group> const& frames,
                         t_cached_ptr<t_bitmap_group> const& icons, std::string const& name);
void create_framed_skill(t_skill const& skill, t_screen_point const& point, t_cached_ptr<t_bitmap_group> const& frames,
                         t_window* parent);
void create_skill_button(t_button* button, t_skill const& skill, t_cached_ptr<t_bitmap_group> const& frames, bool is_empty);

#endif
