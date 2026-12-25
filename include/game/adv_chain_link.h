// A part of the chain on both sides of a border guard; it goes when the guard goes.
//
// Evidence: the debug map has the class.
#ifndef ADV_CHAIN_LINK_H
#define ADV_CHAIN_LINK_H

#include <string>

#include "stationary_adventure_object.h"

class t_adv_chain_link : public t_stationary_adventure_object
{
public:
	t_adv_chain_link(std::string const& model_name);
}; // SIZE(t_adv_chain_link, 0x58)

#endif
