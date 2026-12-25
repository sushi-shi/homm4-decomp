#include "precompiled.h"

#include "adv_chain_link.h"

#include "object_registration.h"

namespace
{
	t_object_registration<t_adv_chain_link> const k_registration(k_adv_object_chain);
}

t_adv_chain_link::t_adv_chain_link(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}
