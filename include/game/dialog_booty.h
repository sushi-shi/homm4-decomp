// The dialog that shows the artifacts won in a combat, to be given to the creatures of the winner.
// What is left when it closes is distributed among them.
#ifndef DIALOG_BOOTY_H
#define DIALOG_BOOTY_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "drag_artifact.h"
#include "window.h"

#include <string>

class t_adventure_frame;
class t_adventure_map;
class t_artifact_list;
class t_bitmap_layer_window;
class t_button;
class t_creature_array;
class t_creature_array_window;
class t_network_message;
class t_player;

class t_dialog_booty : public t_window, public t_drag_artifact_source_holder
{
public:
	enum
	{
		k_max_display = 5,
		k_no_artifact = -1 // in a place of the dialog, or on the mouse; the name is ours
	};

	t_dialog_booty(t_window* parent, t_adventure_frame* frame, t_creature_array& creatures, t_artifact_list& artifacts,
	               std::string const& title, std::string const& text);

	virtual void accept_artifact_drag(t_drag_artifact* drag, t_drag_artifact_source* source);
	virtual void artifact_accepted(t_drag_artifact_source* source, t_window* window);
	virtual void begin_artifact_drag(t_drag_artifact_source* source);
	virtual void restore(t_drag_artifact_source* source);
	virtual void update_artifacts();

protected:
	virtual void on_close();

	// One of the places in which an artifact is seen.
	struct t_booty_display
	{
		int                                   m_index; // of the artifact in the list, or k_no_artifact
		t_counted_ptr<t_drag_artifact_source> m_source;
		t_counted_ptr<t_bitmap_layer_window>  m_frame;
		t_counted_ptr<t_bitmap_layer_window>  m_highlight; // instead of the frame while the artifact is dragged
	}; // SIZE(t_booty_display, 0x10)

	void ok_clicked();
	void scroll_left();
	void scroll_right();
	void update_booty_display();

	t_cached_ptr<t_bitmap_group>           m_bitmaps;
	t_artifact_list*                       m_artifacts;
	t_booty_display                        m_displays[k_max_display];
	int                                    m_first;   // the artifact in the first place
	int                                    m_dragged; // the artifact that hangs on the mouse, or k_no_artifact
	t_counted_ptr<t_button>                m_left_button;
	t_counted_ptr<t_button>                m_right_button;
	t_creature_array*                      m_creatures;
	t_counted_ptr<t_creature_array_window> m_creature_window;
}; // SIZE(t_dialog_booty, 0x13c)

void receive_booty(t_adventure_frame* frame, t_adventure_map* map, t_network_message* message);
bool send_booty(t_player* player, t_creature_array& creatures, t_artifact_list& artifacts, t_adventure_frame* frame);

#endif
