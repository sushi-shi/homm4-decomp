// The dialog in which an army and a garrison exchange creatures.
//
// Evidence: the size is what t_ownable_garrisonable_adv_object::run_garrison_dialog (0x007D61D0) allocates, the base
// classes come from the constructor (0x006B6A60). Only what that function uses is described.
#ifndef DIALOG_GARRISON_H
#define DIALOG_GARRISON_H

#include <string>

#include "adventure_frame_listener.h"
#include "window.h"

class t_adventure_frame;
class t_army;
class t_ownable_garrisonable_adv_object;

class t_dialog_garrison : public t_window, public t_adventure_frame_listener
{
public:
	t_dialog_garrison(t_adventure_frame* frame);
	virtual ~t_dialog_garrison();

	// The army may be 0.
	void init_dialog(t_army* army, t_ownable_garrisonable_adv_object* garrison, std::string const& title, std::string const& message);

private:
	char m_unknown_cc[0x24];
};

#endif
