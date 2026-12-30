#include "fixed_ints.h"
#include "expansion_version_visitor.h"

#include "artifact_properties.h"
#include "creature_traits.h"
#include "editor_adv_artifact.h"
#include "editor_adv_object.h"
#include "editor_army.h"
#include "editor_army_stack.h"
#include "editor_army_stack_visitor.h"
#include "editor_army_troops.h"
#include "editor_creature_dwelling.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "expansion_version.h"
#include "hero_portrait.h"
#include "installed_expansion.h"

namespace
{
	class t_stack_supported_visitor : public t_editor_army_stack_visitor
	{
	public:
		t_stack_supported_visitor()
			: m_is_supported(true)
		{
		}

		virtual void visit(t_editor_creature_stack const& stack);
		virtual void visit(t_editor_hero const& hero);

		bool is_supported() const
		{
			return m_is_supported;
		}

	private:
		bool m_is_supported;
	};
}

void t_stack_supported_visitor::visit(t_editor_creature_stack const& stack)
{
	m_is_supported = get_traits(stack.get_creature_type()).expansion <= get_installed_expansion();
}

void t_stack_supported_visitor::visit(t_editor_hero const& hero)
{
	if (hero.get_portrait_id() >= 0)
		m_is_supported = is_hero_portrait_available(hero.get_portrait_id());
}

bool t_expansion_version_visitor::is_supported(t_editor_adv_object const& object)
{
	m_is_supported = true;
	object.accept(*this);
	return m_is_supported;
}

bool t_expansion_version_visitor::visit(t_editor_adv_artifact const& object)
{
	t_artifact_type artifact = object.get_artifact_type();

	if (m_is_supported)
		m_is_supported = get_expansion_version(artifact) <= get_installed_expansion();
	return false;
}

bool t_expansion_version_visitor::visit(t_editor_conservatory const& object)
{
	if (m_is_supported)
		m_is_supported = get_installed_expansion() >= k_gathering_storm;
	return false;
}

bool t_expansion_version_visitor::visit(t_editor_coliseum const& object)
{
	if (m_is_supported)
		m_is_supported = get_installed_expansion() >= k_gathering_storm;
	return false;
}

bool t_expansion_version_visitor::visit(t_editor_army const& object)
{
	if (m_is_supported)
	{
		t_editor_army_troops const& troops = object.get_troops();

		for (i32 i = 0; i < t_editor_army_troops::k_stack_count; i++)
		{
			t_editor_army_stack const* stack = troops.get_stack(i);

			if (stack != NULL)
			{
				t_stack_supported_visitor visitor;

				stack->accept(visitor);
				if (!visitor.is_supported())
				{
					m_is_supported = false;
					break;
				}
			}
		}
	}
	return false;
}

bool t_expansion_version_visitor::visit(t_editor_random_conservatory const& object)
{
	if (m_is_supported)
		m_is_supported = get_installed_expansion() >= k_winds_of_war;
	return false;
}

bool t_expansion_version_visitor::visit(t_editor_creature_dwelling const& object)
{
	if (m_is_supported && get_installed_expansion() < k_winds_of_war
     && get_traits(object.get_creature_type()).expansion > k_original_game)
		m_is_supported = false;
	return false;
}
