// The objects of the adventure map that move.
//
// Evidence: as for adventure_object.h.
#ifndef ACTOR_H
#define ACTOR_H

#include "adventure_object.h"
#include "screen_point.h"

class t_adv_actor_model;

class t_abstract_adv_actor : virtual public t_abstract_adv_object
{
public:
	virtual t_screen_point           get_frame_offset() const = 0;
	virtual t_adv_actor_model const& get_model() const = 0;

protected:
	virtual void on_model_changed(); // five more virtual functions follow

private:
	char m_unknown_8[4];
};

class t_actor : public t_abstract_adv_actor, public t_adventure_object
{
private:
	char m_unknown_4c[0x28];
};

#endif
