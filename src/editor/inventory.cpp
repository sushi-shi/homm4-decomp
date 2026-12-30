#include "precompiled.h"

#include "inventory.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <string>
#include <utility>

#include "abstract_bitmap.h"
#include "artifact_properties.h"
#include "artifact_slot.h"
#include "bitmap_layer.h"
#include "campaign_editor_strings.h"
#include "capitalize.h"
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
#include "patrol_radius.h"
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

	namespace
	{
		// The original has a picture of the frame in its program: a round hollow, dark above on the left and light below on the
		// right. Its colors here are shades over whatever is behind. Red is the lowest byte and the opacity the highest.
		//
		//        .dddd.
		//      d        d l
		//     d  portrait  l
		//      d          l
		//        ` llll '
		u32 frame_color(i32 x, i32 y, i32 side)
		{
			u32 const shadow = 0x60000000, deep_shadow = 0xB0000000, light = 0xFFFFFFFF;
			double const distance = std::hypot(x - (side - 1) / 2.0, y - (side - 1) / 2.0);
			bool const is_dark = x + y < side;

			if (distance >= side / 2 || distance < side / 2 - 2)
				return 0;
			if (distance >= side / 2 - 1)
				return is_dark ? shadow : light;
			return is_dark ? deep_shadow : 0;
		}
	}

	Image portrait_picture(i32 portrait_id)
	{
		i32 const portrait_side = 52;
		i32 const side = 56;
		auto const& shape = layout.dialog(IDD_HERO_PROPERTIES);
		auto const* control = std::find_if(shape.controls.begin(), shape.controls.end(),
		                                   [](auto const& row) { return row.id == IDC_PORTRAIT; });
		// In the shape of its control, so that the frame stays round.
		Image picture{ side * control->units.width / control->units.height, side, {} };
		i32 const left = (picture.width - side) / 2;

		picture.pixels.resize(size_t(picture.width) * picture.height);
		for (i32 y = 0; y < side; ++y)
			for (i32 x = 0; x < side; ++x)
				picture.pixels[y * picture.width + left + x] = frame_color(x, y, side);
		if (portrait_id == -1)
			return picture;
		auto portrait = get_hero_portrait(portrait_id, portrait_side);

		if (!portrait.get())
			return picture;
		t_memory_bitmap<u16> buffer(portrait_side, portrait_side);

		fill(buffer, buffer.get_rect(), 0x7C1F);
		portrait->draw_to(buffer);
		// The color of the first pixel is transparent, whether the portrait covers it or not.
		u16 const transparent = *buffer.get_data_ptr();
		i32 const pitch = buffer.get_pitch() / sizeof(u16);
		Image const drawn = imageFrom15Bit(buffer.get_data_ptr(), portrait_side, portrait_side, pitch);
		i32 const margin = (side - portrait_side) / 2;

		for (i32 y = 0; y < portrait_side; ++y)
			for (i32 x = 0; x < portrait_side; ++x)
				if (buffer.get_data_ptr()[y * pitch + x] != transparent)
					picture.pixels[(margin + y) * picture.width + left + margin + x] = drawn.pixels[y * portrait_side + x];
		return picture;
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
		: Dialog(resource), m_original(artifacts), m_artifacts(artifacts)
	{
		onClick(IDC_NEW_BUTTON, &t_backpack::on_new_clicked);
		onClick(IDC_REMOVE_BUTTON, &t_backpack::on_remove_clicked);
		onClick(IDC_REMOVE_ALL_BUTTON, &t_backpack::on_remove_all_clicked);
		onSelect(IDC_ARTIFACT_LIST, &t_backpack::on_selection_changed);
		onKey(IDC_ARTIFACT_LIST, &t_backpack::on_key);
	}

	bool t_backpack::is_modified() const
	{
		return !std::equal(m_artifacts.begin(), m_artifacts.end(), m_original.begin(), m_original.end(),
		                   [](auto const& left, auto const& right) { return *left == *right; });
	}

	void t_backpack::onInit()
	{
		auto& list = get<List>(IDC_ARTIFACT_LIST);

		for (auto const& artifact : m_artifacts)
			list.add(artifact->get_name());
		control(IDC_REMOVE_BUTTON).enable(false);
		control(IDC_REMOVE_ALL_BUTTON).enable(!m_artifacts.empty());
	}

	// Retail bug: adding the first artifact selects it but leaves Remove disabled. The list tells of a selection only when the
	// player selects an item.
	void t_backpack::on_new_clicked()
	{
		auto artifact = choose_artifact();

		if (!artifact)
			return;
		auto& list = get<List>(IDC_ARTIFACT_LIST);

		list.select(list.add(artifact->get_name()));
		m_artifacts.emplace_back(std::move(artifact));
		control(IDC_REMOVE_ALL_BUTTON).enable();
	}

	void t_backpack::on_remove_clicked()
	{
		auto& list = get<List>(IDC_ARTIFACT_LIST);
		i32 index = list.selected();

		list.removeItem(index);
		m_artifacts.erase(m_artifacts.begin() + index);
		if (!m_artifacts.empty())
		{
			if (index == list.count())
				index--;
			list.select(index);
		}
		else
		{
			control(IDC_REMOVE_BUTTON).enable(false);
			control(IDC_REMOVE_ALL_BUTTON).enable(false);
		}
	}

	void t_backpack::on_remove_all_clicked()
	{
		get<List>(IDC_ARTIFACT_LIST).clear();
		m_artifacts.clear();
		control(IDC_REMOVE_BUTTON).enable(false);
		control(IDC_REMOVE_ALL_BUTTON).enable(false);
	}

	void t_backpack::on_selection_changed()
	{
		control(IDC_REMOVE_BUTTON).enable(get<List>(IDC_ARTIFACT_LIST).selected() != -1);
	}

	bool t_backpack::on_key(KeyPress press)
	{
		if (get<List>(IDC_ARTIFACT_LIST).selected() == -1 || press.key != Key::Delete)
			return false;
		on_remove_clicked();
		return true;
	}

	namespace
	{
		std::string get_description(t_editor_army_stack const* stack)
		{
			if (!stack)
				return k_empty_slot_str;
			return get_editor_army_stack_description(*stack);
		}

		void set_item_text(List& box, i32 index, std::string const& text)
		{
			i32 selected_index = box.selected();

			box.insert(index, text);
			box.removeItem(index + 1);
			box.select(selected_index);
		}
	}

	t_troops::t_troops(i32 resource, t_editor_army_troops const* original, t_edit_script_context_info const& context,
	                   bool only_creatures)
		: Dialog(resource), m_context(context), m_only_creatures(only_creatures), m_listbox(get<List>(IDC_ARMY_TROOPS_LIST)),
		  m_new_edit_button(get<Button>(IDC_NEW_EDIT_BUTTON)), m_remove_button(get<Button>(IDC_REMOVE_BUTTON)),
		  m_remove_all_button(get<Button>(IDC_REMOVE_ALL_BUTTON))
	{
		if (original)
			troops = m_original = *original;
		m_listbox.setDrag([](i32, i32) { return true; });
		onDoubleClick(IDC_ARMY_TROOPS_LIST, &t_troops::on_double_clicked);
		onClick(IDC_NEW_EDIT_BUTTON, &t_troops::on_new_edit_clicked);
		onClick(IDC_REMOVE_BUTTON, &t_troops::on_remove_clicked);
		onClick(IDC_REMOVE_ALL_BUTTON, &t_troops::on_remove_all_clicked);
		onSelect(IDC_ARMY_TROOPS_LIST, &t_troops::on_selection_changed);
		onMove(IDC_ARMY_TROOPS_LIST, &t_troops::on_dropped);
		onKey(IDC_ARMY_TROOPS_LIST, &t_troops::on_key);
	}

	void t_troops::onInit()
	{
		fill_list();
		split_button_text();
		m_new_edit_button.setText(m_new_text);
		m_new_edit_button.enable(false);
		m_remove_button.enable(false);
		m_remove_all_button.enable(!troops.is_empty());
	}

	// The table has both texts of the button, "new" and "edit", in one.
	void t_troops::split_button_text()
	{
		std::string text = m_new_edit_button.text();
		size_t end = text.find('\n');

		m_new_text = text.substr(0, end);
		text.erase(0, end + 1);
		text.swap(m_edit_text);
	}

	void t_troops::on_double_clicked()
	{
		i32 index = m_listbox.selected();

		if (index == -1)
			return;
		if (troops.get_stack(index))
			edit_stack();
		else
			create_stack();
	}

	void t_troops::edit_stack()
	{
		i32 index = m_listbox.selected();
		t_editor_army_stack* stack = troops.get_stack(index);
		auto* hero = dynamic_cast<t_editor_hero*>(stack);

		if (hero ? edit_hero(*hero, m_context) : edit_creature_stack(dynamic_cast<t_editor_creature_stack&>(*stack)))
		{
			set_item_text(m_listbox, index, get_description(troops.get_stack(index)));
			notify_client();
		}
	}

	void t_troops::on_dropped(i32 source, i32 destination)
	{
		troops.move_stack(source, destination);
		notify_client();
	}

	void t_troops::create_stack()
	{
		if (m_only_creatures)
			on_new_creature_stack();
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
			case ID_NEW_CREATURE_STACK: on_new_creature_stack(); break;
			case ID_NEW_HERO: on_new_hero(); break;
			}
		}
	}

	void t_troops::on_new_creature_stack()
	{
		set_selected_stack(create_creature_stack());
	}

	void t_troops::on_new_edit_clicked()
	{
		i32 index = m_listbox.selected();

		if (troops.get_stack(index))
			edit_stack();
		else
			create_stack();
	}

	void t_troops::on_new_hero()
	{
		set_selected_stack(create_hero(m_context));
	}

	void t_troops::on_remove_clicked()
	{
		i32 index = m_listbox.selected();

		troops.release_stack(index);
		set_item_text(m_listbox, index, k_empty_slot_str);
		notify_client();
		m_new_edit_button.setText(m_new_text);
		m_remove_button.enable(false);
		m_remove_all_button.enable(!troops.is_empty());
	}

	void t_troops::on_remove_all_clicked()
	{
		for (i32 slot = 0; slot < t_editor_army_troops::k_stack_count; slot++)
		{
			if (troops.get_stack(slot))
			{
				troops.release_stack(slot);
				set_item_text(m_listbox, slot, k_empty_slot_str);
			}
		}
		notify_client();
		m_new_edit_button.setText(m_new_text);
		m_remove_button.enable(false);
		m_remove_all_button.enable(false);
	}

	void t_troops::on_selection_changed()
	{
		i32 index = m_listbox.selected();
		std::string const* text;

		if (index != -1)
		{
			if (troops.get_stack(index))
			{
				text = &m_edit_text;
				m_remove_button.enable();
			}
			else
			{
				text = &m_new_text;
				m_remove_button.enable(false);
			}
			m_new_edit_button.enable();
		}
		else
		{
			text = &m_new_text;
			m_new_edit_button.enable(false);
			m_remove_button.enable(false);
		}
		m_new_edit_button.setText(*text);
	}

	// A disabled dialog shows an army without stacks.
	void t_troops::onEnable(bool enabled)
	{
		m_listbox.enable(enabled);
		m_listbox.clear();
		if (enabled)
			troops = m_original;
		else
			troops = t_editor_army_troops();
		notify_client();
		fill_list();
		m_new_edit_button.setText(m_new_text);
		m_new_edit_button.enable(false);
		m_remove_button.enable(false);
		m_remove_all_button.enable(!troops.is_empty());
	}

	bool t_troops::on_key(KeyPress press)
	{
		if (press.key == Key::Delete)
		{
			i32 index = m_listbox.selected();

			if (index != -1 && troops.get_stack(index))
			{
				on_remove_clicked();
				return true;
			}
		}
		return false;
	}

	void t_troops::set_selected_stack(std::unique_ptr<t_editor_army_stack> stack)
	{
		if (!stack)
			return;

		i32 index = m_listbox.selected();

		troops.set_stack(index, std::move(stack));
		set_item_text(m_listbox, index, get_description(troops.get_stack(index)));
		notify_client();
		m_new_edit_button.setText(m_edit_text);
		m_remove_button.enable();
		m_remove_all_button.enable();
	}

	void t_troops::fill_list()
	{
		for (i32 slot = 0; slot < t_editor_army_troops::k_stack_count; slot++)
			m_listbox.add(get_description(troops.get_stack(slot)));
	}

	void t_troops::notify_client()
	{
		if (on_troops_changed)
			on_troops_changed(troops);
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
