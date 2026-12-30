#include "precompiled.h"

#include "edit_object.h"

#include <algorithm>
#include <functional>
#include <string>

#include "creature_traits.h"
#include "edit_adv_object_context.h"
#include "editor_layout.h"
#include "editor_random_monster.h"
#include "events.h"
#include "format_string.h"
#include "inventory.h"
#include "link_pane.h"
#include "random_monster_experience.h"
#include "typed_number.h"

namespace
{
	using namespace dialogs;

	class t_general_page : public editor::t_object_page
	{
	public:
		t_general_page(t_editor_random_monster_base& object, t_edit_adv_object_context const& context)
			: t_object_page(IDD_RANDOM_MONSTER_PROPERTIES), m_patrol(object), m_link(object, context)
		{
			editor::translate_dialog(*this);
		}

	private:
		editor::t_patrol m_patrol;
		editor::t_link_pane m_link;

		void onInit() override
		{
			editor::place_panel(*this, IDC_PATROL_INFO_PANE, m_patrol);
			editor::place_panel(*this, IDC_LINK_PANE, m_link);
		}

		void onOK() override
		{
			m_changed = m_patrol.apply();
			m_changed |= m_link.apply();
		}
	};

	struct t_range
	{
		i32 minimum = 0;
		i32 maximum = 0;

		friend bool operator==(t_range const&, t_range const&) = default;
	};

	// The range in experience of so many PEONs.
	//
	// Retail bug: from some hundred million PEONs on the product runs over, and the page lists other numbers of creatures.
	t_range experience_of(t_range const& strength)
	{
		u32 const peasant = u32(get_traits(k_creature_peasant).experience);

		return { i32(u32(strength.minimum) * peasant), i32(u32(strength.maximum) * peasant) };
	}

	// How many creatures of each kind have the strength, a kind on each line: "3-5 Orcs".
	std::string list_armies(t_range const& experience, std::function<bool(t_creature_type)> const& is_allowed)
	{
		std::string result;

		for (i32 i = k_creature_air_elemental; i < k_creature_count; ++i)
		{
			auto type = t_creature_type(i);

			if (is_sea_creature(type) || !is_allowed(type))
				continue;
			i32 const each = get_traits(type).experience;
			i32 const least = std::max(1, experience.minimum / each);
			i32 const most = std::max(1, experience.maximum / each);

			if (!result.empty())
				result += '\n';
			result += most != least ? format_string("%i-%i ", least, most) : format_string("%i ", least);
			result += get_creature_name(type, most, false, false);
		}
		return result;
	}

	// How strong the army is: the experience that the game takes for such a monster, or a strength of the map maker's own,
	// which the dialog counts in PEONs, "Peasant Equivalent Opponent Number". In either case the page lists how many creatures
	// of each kind that makes.
	class t_strength_page : public editor::t_object_page
	{
	public:
		// The level is the one that the game takes the usual strength of. The kinds are those that the army can be of.
		t_strength_page(t_editor_random_monster_base& object, i32 level, std::function<bool(t_creature_type)> is_allowed)
			: t_object_page(IDD_RANDOM_MONSTER_STRENGTH), m_object(object), m_level(level), m_is_allowed(std::move(is_allowed)),
			  m_strength(strength_of(object))
		{
			editor::translate_dialog(*this);
			onClick(IDC_CUSTOM_STRENGTH, &t_strength_page::choose_custom);
			onFocusLost(IDC_MINIMUM_STRENGTH, &t_strength_page::take_minimum);
			onFocusLost(IDC_MAXIMUM_STRENGTH, &t_strength_page::take_maximum);
		}

	private:
		t_editor_random_monster_base& m_object;
		i32 m_level;
		std::function<bool(t_creature_type)> m_is_allowed;
		t_range m_strength; // in PEONs; 0, both, without a strength of the map maker's own

		static t_range strength_of(t_editor_random_monster_base const& object)
		{
			if (object.get_minimum_strength() <= 0)
				return {};
			return { object.get_minimum_strength(), object.get_maximum_strength() };
		}

		bool is_custom() const { return get<Button>(IDC_CUSTOM_STRENGTH).check() != 0; }

		void onInit() override
		{
			i32 const longest_step = 32767;

			Dialog::onInit();
			get<Button>(IDC_CUSTOM_STRENGTH).setCheck(m_strength.minimum > 0);
			for (i32 id : { IDC_MINIMUM_STRENGTH, IDC_MAXIMUM_STRENGTH })
				get<Edit>(id).setLimit(k_digits);
			for (i32 id : { IDC_MINIMUM_STRENGTH_SPIN, IDC_MAXIMUM_STRENGTH_SPIN })
				get<Spin>(id).setRange(1, longest_step);
			if (is_custom())
				show_strength();
			enable_strength();
			show_armies();
		}

		void enable_strength()
		{
			for (i32 id : { IDC_MINIMUM_STRENGTH, IDC_MINIMUM_STRENGTH_SPIN, IDC_MAXIMUM_STRENGTH, IDC_MAXIMUM_STRENGTH_SPIN })
				control(id).enable(is_custom());
		}

		void show_strength()
		{
			control(IDC_MINIMUM_STRENGTH).setText(std::to_string(m_strength.minimum));
			control(IDC_MAXIMUM_STRENGTH).setText(std::to_string(m_strength.maximum));
		}

		void show_armies()
		{
			t_range experience;

			if (is_custom())
				experience = experience_of(m_strength);
			else
				get_random_monster_experience_range(m_level, experience.minimum, experience.maximum);
			control(IDC_STRENGTH_CONFIGURATIONS).setText(list_armies(experience, m_is_allowed));
		}

		void choose_custom()
		{
			m_strength = is_custom() ? t_range{ 1, 1 } : t_range{};
			enable_strength();
			show_strength();
			show_armies();
		}

		i32 typed(i32 id) const { return std::clamp(editor::typed_number(control(id).text()), 1, k_maximum_strength); }

		// The number that the player leaves draws the other one along if they are in the wrong order.
		void take_minimum()
		{
			i32 const minimum = typed(IDC_MINIMUM_STRENGTH);

			take({ minimum, std::max(minimum, editor::typed_number(control(IDC_MAXIMUM_STRENGTH).text())) });
		}

		void take_maximum()
		{
			i32 const maximum = typed(IDC_MAXIMUM_STRENGTH);

			take({ std::min(maximum, editor::typed_number(control(IDC_MINIMUM_STRENGTH).text())), maximum });
		}

		void take(t_range const& strength)
		{
			correct(IDC_MINIMUM_STRENGTH, strength.minimum);
			correct(IDC_MAXIMUM_STRENGTH, strength.maximum);
			if (strength == m_strength)
				return;
			m_strength = strength;
			show_armies();
		}

		void correct(i32 id, i32 number)
		{
			if (editor::typed_number(control(id).text()) != number)
				control(id).setText(std::to_string(number));
		}

		void onOK() override
		{
			auto const* edit = root().focused();

			// The number is taken when its edit loses the focus.
			if (edit == &control(IDC_MINIMUM_STRENGTH) || edit == &control(IDC_MAXIMUM_STRENGTH))
				setFocus(nullptr);
			if (m_strength == strength_of(m_object))
				return;
			m_object.set_strength_range(m_strength.minimum, m_strength.maximum);
			m_changed = true;
		}

		static constexpr i32 k_digits = 9;
		static constexpr i32 k_maximum_strength = 999999999;
	};

	bool edit_monster(t_editor_random_monster_base& monster, t_strength_page& strength, t_edit_adv_object_context const& context)
	{
		t_general_page general(monster, context);
		auto events = editor::events_page(monster, context);
		Sheet sheet(editor::properties_title(monster));

		sheet.addPage(general);
		sheet.addPage(strength);
		if (events)
			sheet.addPage(*events);
		return sheet.run() == IDOK && (general.changed() || strength.changed() || (events && events->changed()));
	}
}

namespace editor
{
	bool edit(t_editor_random_monster& monster, t_edit_adv_object_context const& context)
	{
		i32 const level = monster.get_level();
		t_strength_page strength(monster, level, [level](t_creature_type type) { return get_traits(type).level == level; });

		return edit_monster(monster, strength, context);
	}

	// Of any kind, with the usual strength of the third level.
	bool edit(t_editor_random_random_monster& monster, t_edit_adv_object_context const& context)
	{
		i32 const usual_level = 3;
		t_strength_page strength(monster, usual_level, [](t_creature_type) { return true; });

		return edit_monster(monster, strength, context);
	}
}
