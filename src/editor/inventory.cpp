#include "precompiled.h"

#include "inventory.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <string>
#include <utility>

#include "abstract_bitmap.h"
#include "artifact_properties.h"
#include "artifact_slot.h"
#include "bitmap_layer.h"
#include "campaign_editor_strings.h"
#include "capitalize.h"
#include "creature_traits.h"
#include "dialogs/Layout.h"
#include "dialogs/MainWindow.h"
#include "edit_adv_object_context.h"
#include "edit_object.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "editor_layout.h"
#include "editor_ownable_adv_object.h"
#include "editor_player_name.h"
#include "get_editor_army_stack_description.h"
#include "hero_portrait.h"
#include "installed_expansion.h"
#include "replace_keywords.h"
#include "spell_properties.h"

namespace editor
{
	using namespace dialogs;

	void fill_owners(dialogs::Combo& choices, t_player_color owner)
	{
		choices.setItemData(choices.add(get_editor_player_name(k_player_gray)), k_player_gray);
		for (i32 i = 0; i < k_max_players; ++i)
			choices.setItemData(choices.add(get_editor_player_name(t_player_color(i))), i);
		choices.select(choices.itemWith(owner));
	}

	t_player_color selected_owner(dialogs::Dialog& dialog)
	{
		return t_player_color(dialog.get<dialogs::Combo>(IDC_OWNER).selectedData(k_player_gray));
	}

	namespace
	{
		i32 number_of(std::string const& text)
		{
			i32 number = 0;

			std::from_chars(text.data(), text.data() + text.size(), number);
			return number;
		}
	}

	i32 number_in(Dialog const& dialog, i32 edit, i32 minimum, i32 maximum)
	{
		return std::clamp(number_of(dialog.control(edit).text()), minimum, maximum);
	}

	void limit_number(Dialog& dialog, i32 edit, i32 minimum, i32 maximum)
	{
		i32 const number = number_in(dialog, edit, minimum, maximum);

		if (number != number_of(dialog.control(edit).text()))
			dialog.control(edit).setText(std::to_string(number));
	}

	namespace
	{
		// Puts "&" in front of the first letter or digit that is not in use yet.
		std::string with_mnemonic(std::string text, std::string& used)
		{
			for (size_t place = 0; place < text.size(); ++place)
			{
				i32 letter = mnemonicOf("&" + text.substr(place, 1));

				if (std::isalnum(static_cast<u8>(text[place])) && used.find(char(letter)) == std::string::npos)
				{
					used += char(letter);
					return text.insert(place, "&");
				}
			}
			return text;
		}
	}

	t_owner_pane::t_owner_pane(t_editor_ownable_adv_object& object, t_edit_adv_object_context const& context)
		: Dialog(IDD_OWNABLE_OWNER), m_object(object)
	{
		std::string used;

		translate_dialog(*this);
		for (auto* child : children())
			if (i32 letter = mnemonicOf(child->text()))
				used += char(letter);
		for (i32 i = 0; i < k_max_players; ++i)
		{
			auto color = capitalize(get_player_color_name(t_player_color(i)));

			control(IDC_OWNER_RED + i).setText(replace_keywords(k_player_name_fmt_str, "%color", with_mnemonic(color, used)));
		}
		auto owner = object.get_owner();

		setRadio(IDC_OWNER_NO_PLAYER, owner == k_player_gray ? 0 : owner + 1);
		if (!context.has_players())
			for (i32 id = IDC_OWNER_NO_PLAYER; id <= IDC_OWNER_TEAL; ++id)
				control(id).enable(false);
	}

	bool t_owner_pane::apply()
	{
		i32 button = radio(IDC_OWNER_NO_PLAYER);
		auto owner = button == 0 ? k_player_gray : t_player_color(button - 1);

		if (owner == m_object.get_owner())
			return false;
		m_object.set_owner(owner);
		return true;
	}

	Image portrait_picture(i32 portrait_id)
	{
		i32 const side = 52;

		if (portrait_id == -1)
			return {};
		auto portrait = get_hero_portrait(portrait_id, side);

		if (!portrait.get())
			return {};
		t_memory_bitmap<u16> buffer(side, side);

		fill(buffer, buffer.get_rect(), 0);
		portrait->draw_to(buffer);
		return imageFrom15Bit(buffer.get_data_ptr(), side, side, buffer.get_pitch() / sizeof(u16));
	}

	t_ai_page::t_ai_page(t_ai_importance current) : Page(IDD_AI_DATA_PROPERTY_PAGE), importance(current)
	{
		translate_dialog(*this);
	}

	void t_ai_page::onInit()
	{
		auto& choice = get<Combo>(IDC_AI_IMPORTANCE);

		choice.add(k_ai_importance_normal_str);
		choice.add(k_ai_importance_high_str);
		choice.add(k_ai_importance_vital_str);
		choice.select(importance);
	}

	void t_ai_page::onOK()
	{
		importance = t_ai_importance(get<Combo>(IDC_AI_IMPORTANCE).selected());
	}

	void place_panel(Dialog& owner, i32 frame, Dialog& panel)
	{
		auto& placeholder = owner.control(frame);

		translate_dialog(panel);
		panel.create(owner);
		panel.placeAt(placeholder);
		placeholder.remove();
	}

	namespace
	{
		class t_choice : public Dialog
		{
		public:
			t_choice(i32 resource, i32 id) : Dialog(resource), list(get<List>(id))
			{
				translate_dialog(*this);
				onDoubleClick(id, &t_choice::onOK);
				onSelect(id, &t_choice::update);
			}

			void onInit() override { update(); }

			void onOK() override
			{
				if (acceptable())
					Dialog::onOK();
			}

			List& list;

		protected:
			virtual bool acceptable() const { return list.selected() >= 0; }
			void update() { control(IDOK).enable(acceptable()); }
		};
	}

	bool choose_spell(t_spell& spell, std::bitset<k_spell_count> const& allowed)
	{
		t_choice dialog(IDD_SELECT_SPELL, IDC_SPELLS);

		for (i32 i = 0; i < k_spell_count; ++i)
		{
			auto type = t_spell(i);

			if (allowed[i] && is_teachable(type))
				dialog.list.setItemData(dialog.list.add(get_spell_name(type)), type);
		}
		if (dialog.list.count() == 0)
			return false;
		dialog.list.select(std::max(0, dialog.list.itemWith(spell)));
		if (dialog.run() != IDOK)
			return false;
		spell = t_spell(dialog.list.itemData(dialog.list.selected()));
		return true;
	}

	bool choose_artifact_priority(t_artifact_set const& available, t_artifact_type& type, t_ai_importance& priority)
	{
		t_choice dialog(IDD_ARTIFACT_AI_IMPORTANCE, IDC_ARTIFACT_LIST);
		auto& choice = dialog.get<Combo>(IDC_AI_IMPORTANCE);

		for (i32 i = 0; i < k_artifact_type_count; ++i)
			if (available[i])
				dialog.list.setItemData(dialog.list.add(get_artifact_type_name(t_artifact_type(i))), i);

		if (dialog.list.count() == 0)
		{
			messageBox(k_no_more_artifacts_for_ai_importance_str, dialog.text(), Buttons::OK, Sign::Warning);
			return false;
		}
		dialog.list.select(0);
		choice.add(k_ai_importance_high_str);
		choice.add(k_ai_importance_vital_str);
		choice.select(0);
		if (dialog.run() != IDOK)
			return false;
		type = t_artifact_type(dialog.list.itemData(dialog.list.selected()));
		priority = choice.selected() == 0 ? k_ai_importance_high : k_ai_importance_vital;
		return true;
	}

	namespace
	{
		// With an amount, or without one, when the list takes the room of the number too.
		class t_artifact_choice : public t_choice
		{
		public:
			t_artifact_choice(t_artifact_slot slot, bool one_handed, t_artifact_type selected, i32 const* number)
				: t_choice(IDD_CREATE_ARTIFACT, IDC_ARTIFACT_LIST), m_numbered(number != nullptr)
			{
				auto& edit = control(IDC_CREATE_ARTIFACT_AMOUNT);

				for (i32 i = 0; i < k_artifact_type_count; ++i)
				{
					auto type = t_artifact_type(i);

					if (is_cut(type))
						continue;
					auto kind = get_slot(type);

					if (slot != k_artifact_slot_none && (kind == k_artifact_slot_none || !get_hero_slots(kind)[slot]))
						continue;
					if (one_handed && kind == k_artifact_slot_both_hands)
						continue;
					list.setItemData(list.add(get_artifact_type_name(type)), type);
				}
				if (selected != k_artifact_none)
					list.select(list.itemWith(selected));
				if (number)
				{
					control(IDC_CREATE_ARTIFACT_AMOUNT_LABEL).show();
					edit.show();
					edit.setText(std::to_string(*number));
					onChange(IDC_CREATE_ARTIFACT_AMOUNT, &t_artifact_choice::update);
				}
				else
				{
					auto room = list.rect();

					room.height = edit.rect().bottom() - room.y;
					list.setRect(room);
				}
			}

			// The spell is asked for over this dialog, which stays if the player cancels that.
			void onOK() override
			{
				if (!acceptable())
					return;
				auto chosen = create_artifact(t_artifact_type(list.itemData(list.selected())));

				if (auto* written = dynamic_cast<t_editor_spell_artifact*>(chosen.get()))
				{
					auto spell = written->get_spell();

					if (!choose_spell(spell))
						return;
					written->set_spell(spell);
				}
				artifact = std::move(chosen);
				amount = m_numbered ? entered() : 0;
				Dialog::onOK();
			}

			std::unique_ptr<t_editor_artifact> artifact;
			i32 amount = 0;

		private:
			i32 entered() const
			{
				auto const& text = control(IDC_CREATE_ARTIFACT_AMOUNT).text();
				i32 number = 0;

				std::from_chars(text.data(), text.data() + text.size(), number);
				return number;
			}

			bool acceptable() const override { return list.selected() >= 0 && (!m_numbered || entered() > 0); }

			bool m_numbered;
		};
	}

	std::unique_ptr<t_editor_artifact> choose_artifact(t_artifact_slot slot, bool one_handed, t_artifact_type selected)
	{
		t_artifact_choice dialog(slot, one_handed, selected, nullptr);

		dialog.run();
		return std::move(dialog.artifact);
	}

	std::unique_ptr<t_editor_artifact> choose_artifacts(i32& amount)
	{
		i32 const one = 1;
		t_artifact_choice dialog(k_artifact_slot_none, false, k_artifact_none, &one);

		if (dialog.run() == IDOK)
			amount = dialog.amount;
		return std::move(dialog.artifact);
	}

	bool change_artifacts(std::unique_ptr<t_editor_artifact>& artifact, i32& amount)
	{
		t_artifact_choice dialog(k_artifact_slot_none, false, artifact->get_type(), &amount);

		dialog.setText(k_artifact_dialog_edit_title_str);
		if (dialog.run() != IDOK)
			return false;
		artifact = std::move(dialog.artifact);
		amount = dialog.amount;
		return true;
	}

	t_backpack::t_backpack(t_artifacts const& artifacts, i32 resource)
		: Dialog(resource), m_artifacts(artifacts)
	{
		onKey(IDC_ARTIFACT_LIST, &t_backpack::press_key);
		onClick(IDC_NEW_BUTTON, &t_backpack::add);
		onClick(IDC_REMOVE_BUTTON, &t_backpack::remove_one);
		onClick(IDC_REMOVE_ALL_BUTTON, &t_backpack::clear_all);
		onSelect(IDC_ARTIFACT_LIST, &t_backpack::update);
	}

	void t_backpack::onInit()
	{
		auto& list = get<List>(IDC_ARTIFACT_LIST);

		for (auto const& artifact : m_artifacts)
			list.add(artifact->get_name());
		update();
	}

	bool t_backpack::press_key(KeyPress press)
	{
		if (press.key != Key::Delete || get<List>(IDC_ARTIFACT_LIST).selected() < 0)
			return false;
		remove_one();
		return true;
	}

	void t_backpack::update()
	{
		control(IDC_REMOVE_BUTTON).enable(get<List>(IDC_ARTIFACT_LIST).selected() >= 0);
		control(IDC_REMOVE_ALL_BUTTON).enable(!m_artifacts.empty());
	}

	// Retail bug: the first artifact is selected, but Remove stays disabled until the player clicks on it.
	void t_backpack::add()
	{
		if (auto item = choose_artifact())
		{
			auto& list = get<List>(IDC_ARTIFACT_LIST);

			list.select(list.add(item->get_name()));
			m_artifacts.emplace_back(std::move(item));
			control(IDC_REMOVE_ALL_BUTTON).enable();
		}
	}

	void t_backpack::remove_one()
	{
		auto& list = get<List>(IDC_ARTIFACT_LIST);
		i32 index = list.selected();

		if (index < 0)
			return;
		list.removeItem(index);
		m_artifacts.erase(m_artifacts.begin() + index);
		list.select(std::min(index, list.count() - 1));
		update();
	}

	void t_backpack::clear_all()
	{
		get<List>(IDC_ARTIFACT_LIST).clear();
		m_artifacts.clear();
		update();
	}

	namespace
	{
		class t_creature_properties : public Dialog
		{
		public:
			explicit t_creature_properties(t_editor_creature_stack& stack)
				: Dialog(IDD_CREATURE_STACK_PROPERTIES), m_stack(stack), m_bag(stack.get_artifacts(), IDD_ARTIFACT_BACKPACK)
			{
				translate_dialog(*this);
				onClick(IDC_CREATURE_CUSTOM_QUANTITY, &t_creature_properties::update);
			}

			void onInit() override
			{
				auto& creatures = get<Combo>(IDC_CREATURE_TYPE);

				for (i32 i = k_creature_air_elemental; i < k_creature_count; ++i)
				{
					auto type = t_creature_type(i);

					if (get_traits(type).expansion <= get_installed_expansion())
						creatures.setItemData(creatures.add(get_traits(type).name), type);
				}
				creatures.select(std::max(0, creatures.itemWith(m_stack.get_creature_type())));
				get<Edit>(IDC_CREATURE_QUANTITY).setLimit(5);
				get<Spin>(IDC_CREATURE_QUANTITY_SPIN).setRange(1, k_maximum_quantity);
				get<Button>(IDC_CREATURE_CUSTOM_QUANTITY).setCheck(m_stack.get_quantity() != 0);
				update();
				place_panel(*this, IDC_PANE, m_bag);
			}

			void onOK() override
			{
				auto& creatures = get<Combo>(IDC_CREATURE_TYPE);
				i32 count = 0;

				if (get<Button>(IDC_CREATURE_CUSTOM_QUANTITY).check())
				{
					auto const& value = control(IDC_CREATURE_QUANTITY).text();

					std::from_chars(value.data(), value.data() + value.size(), count);
					count = std::clamp(count, 1, k_maximum_quantity);
				}
				m_stack.set_creature_type(t_creature_type(creatures.itemData(creatures.selected())));
				m_stack.set_quantity(count);
				m_stack.set_artifacts(m_bag.artifacts());
				Dialog::onOK();
			}

		private:
			static constexpr i32 k_maximum_quantity = 32767;
			t_editor_creature_stack& m_stack;
			t_backpack m_bag;

			void update()
			{
				bool custom = get<Button>(IDC_CREATURE_CUSTOM_QUANTITY).check() != 0;

				control(IDC_CREATURE_QUANTITY).enable(custom);
				control(IDC_CREATURE_QUANTITY_SPIN).enable(custom);
				control(IDC_CREATURE_QUANTITY).setText(custom ? std::to_string(std::max(1, m_stack.get_quantity())) : "");
			}
		};
	}

	t_troops::t_troops(i32 resource, t_editor_army_troops const* original, t_edit_script_context_info const& context,
	                   bool only_creatures)
		: Dialog(resource), m_context(context), m_only_creatures(only_creatures)
	{
		if (original)
			troops = m_original = *original;
		get<List>(IDC_ARMY_TROOPS_LIST).setDrag([](i32, i32) { return true; });
		onMove(IDC_ARMY_TROOPS_LIST, &t_troops::move);
		onKey(IDC_ARMY_TROOPS_LIST, &t_troops::press_key);
		onClick(IDC_NEW_EDIT_BUTTON, &t_troops::edit);
		onDoubleClick(IDC_ARMY_TROOPS_LIST, &t_troops::edit);
		onClick(IDC_REMOVE_BUTTON, &t_troops::remove_one);
		onClick(IDC_REMOVE_ALL_BUTTON, &t_troops::clear_all);
		onSelect(IDC_ARMY_TROOPS_LIST, &t_troops::update);
	}

	void t_troops::onInit()
	{
		auto const& labels = control(IDC_NEW_EDIT_BUTTON).text();
		auto split = labels.find('\n');

		m_new = labels.substr(0, split);
		m_edit = split == std::string::npos ? m_new : labels.substr(split + 1);
		refresh(-1);
	}

	void t_troops::onEnable(bool enabled)
	{
		troops = enabled ? m_original : t_editor_army_troops();
		if (!m_new.empty())
			refresh(-1);
	}

	bool t_troops::press_key(KeyPress press)
	{
		i32 slot = get<List>(IDC_ARMY_TROOPS_LIST).selected();

		if (press.key != Key::Delete || slot < 0 || !troops.get_stack(slot))
			return false;
		remove_one();
		return true;
	}

	void t_troops::move(i32 from, i32 to)
	{
		troops.move_stack(from, to);
		update();
	}

	void t_troops::refresh(i32 selected)
	{
		auto& list = get<List>(IDC_ARMY_TROOPS_LIST);

		list.clear();
		for (i32 i = 0; i < t_editor_army_troops::k_stack_count; ++i)
		{
			auto const* stack = troops.get_stack(i);

			list.add(stack ? get_editor_army_stack_description(*stack) : k_empty_slot_str.get());
		}
		list.select(selected);
		update();
	}

	void t_troops::update()
	{
		i32 slot = get<List>(IDC_ARMY_TROOPS_LIST).selected();
		bool present = slot >= 0 && troops.get_stack(slot);

		control(IDC_NEW_EDIT_BUTTON).enable(slot >= 0);
		control(IDC_NEW_EDIT_BUTTON).setText(present ? m_edit : m_new);
		control(IDC_REMOVE_BUTTON).enable(present);
		control(IDC_REMOVE_ALL_BUTTON).enable(!troops.is_empty());
	}

	void t_troops::edit()
	{
		i32 slot = get<List>(IDC_ARMY_TROOPS_LIST).selected();

		if (slot == -1)
			return;
		auto* original = troops.get_stack(slot);
		std::unique_ptr<t_editor_army_stack> copy;

		if (original)
			copy = original->clone();
		else if (m_only_creatures)
			copy = std::make_unique<t_editor_creature_stack>();
		else
		{
			MenuItemTemplate const rows[] = {
				{ 0, MenuItemKind::Command, ID_NEW_CREATURE_STACK },
				{ 0, MenuItemKind::Command, ID_NEW_HERO },
			};
			Menu menu(rows);

			menu.setTexts({ k_new_stack_menu_creature_str, k_new_stack_menu_hero_str });
			switch (runContextMenu(menu))
			{
			case ID_NEW_CREATURE_STACK: copy = std::make_unique<t_editor_creature_stack>(); break;
			case ID_NEW_HERO:
				copy = create_hero(m_context);
				if (copy)
				{
					troops.set_stack(slot, std::move(copy));
					refresh(slot);
				}
				return;
			default: return;
			}
		}

		if (auto* stack = dynamic_cast<t_editor_creature_stack*>(copy.get()))
		{
			t_creature_properties dialog(*stack);

			if (dialog.run() != IDOK)
				return;
		}
		else if (!edit_hero(dynamic_cast<t_editor_hero&>(*copy), m_context))
			return;
		troops.set_stack(slot, std::move(copy));
		refresh(slot);
	}

	void t_troops::remove_one()
	{
		i32 slot = get<List>(IDC_ARMY_TROOPS_LIST).selected();

		if (slot >= 0)
		{
			troops.release_stack(slot);
			refresh(slot);
		}
	}

	void t_troops::clear_all()
	{
		troops = t_editor_army_troops();
		refresh(get<List>(IDC_ARMY_TROOPS_LIST).selected());
	}

	t_patrol::t_patrol(t_editor_patroller& object) : Dialog(IDD_PATROL_INFO), m_object(object)
	{
		onClick(IDC_CUSTOM_PATROL, &t_patrol::enable_patrol);
		onClick(IDC_PATROL_GUARD, &t_patrol::change_type);
		onClick(IDC_PATROL_WANDER, &t_patrol::change_type);
		onSelect(IDC_PATROL_RADIUS_SLIDER, &t_patrol::change_radius);
	}

	void t_patrol::onInit()
	{
		auto const* info = m_object.get_patrol_info();

		get<Button>(IDC_CUSTOM_PATROL).setCheck(info != nullptr);
		update(info ? i32(info->get_type()) : -1, info ? info->get_radius() : k_default_guard_radius);
	}

	void t_patrol::enable_patrol()
	{
		update(get<Button>(IDC_CUSTOM_PATROL).check() ? i32(t_editor_patrol_info::k_type_guard) : -1,
		       k_default_guard_radius);
	}

	void t_patrol::change_type()
	{
		i32 type = radio(IDC_PATROL_GUARD);

		update(type, type == t_editor_patrol_info::k_type_guard ? k_max_guard_radius : k_unlimited_patrol_radius);
	}

	void t_patrol::update(i32 type, i32 radius)
	{
		bool wandering = type == t_editor_patrol_info::k_type_wander;
		auto& slider = get<Gauge>(IDC_PATROL_RADIUS_SLIDER);

		for (auto* child : children())
			if (child->id() != IDC_CUSTOM_PATROL)
				child->enable(type >= 0);
		setRadio(IDC_PATROL_GUARD, type);
		for (i32 id : { IDC_PATROL_RADIUS_LABEL, IDC_PATROL_RADIUS_SLIDER, IDC_PATROL_RADIUS,
		                IDC_PATROL_MIN_RADIUS, IDC_PATROL_MAX_RADIUS })
			control(id).show(wandering);
		slider.setRange(k_min_patrol_radius, wandering ? k_max_wander_radius + 1 : k_max_guard_radius);
		slider.setPosition(radius == k_unlimited_patrol_radius ? k_max_wander_radius + 1 : radius);
		control(IDC_PATROL_MIN_RADIUS).setText(std::to_string(k_min_patrol_radius));
		control(IDC_PATROL_MAX_RADIUS).setText(k_unlimited_str);
		change_radius();
	}

	void t_patrol::change_radius()
	{
		i32 radius = get<Gauge>(IDC_PATROL_RADIUS_SLIDER).position();

		control(IDC_PATROL_RADIUS).setText(radius > k_max_wander_radius ? k_unlimited_str.get() : std::to_string(radius));
	}

	bool t_patrol::apply()
	{
		auto const* previous = m_object.get_patrol_info();

		if (!get<Button>(IDC_CUSTOM_PATROL).check())
		{
			if (!previous)
				return false;
			m_object.set_patrol_info(nullptr);
			return true;
		}
		auto type = t_editor_patrol_info::t_type(radio(IDC_PATROL_GUARD));
		i32 radius = get<Gauge>(IDC_PATROL_RADIUS_SLIDER).position();

		if (radius > k_max_wander_radius)
			radius = k_unlimited_patrol_radius;
		if (previous && previous->get_type() == type && previous->get_radius() == radius)
			return false;
		m_object.set_patrol_info(std::make_unique<t_editor_patrol_info>(type, radius));
		return true;
	}
}
