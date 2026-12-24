#include "precompiled.h"

#include "artifact_spell_icon.h"

#include "artifact.h"
#include "artifact_effect.h"
#include "artifact_effect_visitor.h"
#include "spell_icon.h"
#include "va.h"

namespace
{
	// Finds the first spell of an artifact.
	class t_icon_visitor : public t_artifact_effect_visitor
	{
	public:
		t_cached_ptr<t_bitmap_layer> get_icon(t_artifact const& artifact, int size);
		virtual bool                 visit_spell(t_artifact_prop::t_single_spell& effect);

	private:
		int                          m_size;
		t_cached_ptr<t_bitmap_layer> m_icon;
	};

	VA(0x00551bb0, 0x10e)
	t_cached_ptr<t_bitmap_layer> t_icon_visitor::get_icon(t_artifact const& artifact, int size)
	{
		m_icon = t_cached_ptr<t_bitmap_layer>();
		m_size = size;
		artifact.accept(*this);
		return m_icon;
	}

	VA(0x00551cc0, 0x112)
	bool t_icon_visitor::visit_spell(t_artifact_prop::t_single_spell& effect)
	{
		m_icon = get_spell_icon(effect.get_spell(), m_size);
		return true;
	}
}

VA(0x00551de0, 0xdb)
t_cached_ptr<t_bitmap_layer> get_artifact_spell_icon(t_artifact const& artifact, int size)
{
	t_icon_visitor visitor;

	return visitor.get_icon(artifact, size);
}
