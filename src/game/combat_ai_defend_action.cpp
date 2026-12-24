#include "precompiled.h"

#include "combat_ai_defend_action.h"

#include "battlefield.h"
#include "va.h"

#include <iostream>

// It is what is left if there is nothing better.
VA(0x005e3710, 0x7)
void t_combat_ai_defend_action::weigh_action(t_combat_ai const& ai)
{
	m_never_use = true;
}

VA(0x005e3720, 0x8)
void t_combat_ai_defend_action::perform_action()
{
	m_battlefield.defend();
}
