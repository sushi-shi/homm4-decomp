#include "precompiled.h"

#include "combat_ai_wait_action.h"

#include "battlefield.h"
#include "va.h"

#include <iostream>

void t_combat_ai_wait_action::weigh_action(t_combat_ai const& ai)
{
	m_never_use = true;
}

VA(0x005e78c0, 0x8)
void t_combat_ai_wait_action::perform_action()
{
	m_battlefield.wait_action();
}
