// Quicksand, which a spell puts on the battlefield.
//
// Evidence: the constructor 0x007f1620 gives the layout, the function table at
// 0x0098fa24 the virtual functions.
#ifndef QUICKSAND_H
#define QUICKSAND_H

#include "combat_actor.h"

class t_quicksand : public t_combat_actor
{
public:
	t_quicksand(t_battlefield& battlefield);

	virtual t_combat_object_type get_object_type() const;
	virtual bool                 is_quicksand() const;
	virtual bool                 is_underlay() const;
	virtual void                 on_placed();
	virtual void                 on_removed();
	virtual bool                 read(t_combat_reader& reader);

protected:
	t_battlefield& m_battlefield;
}; // SIZE(t_quicksand, 0x9c)

#endif
