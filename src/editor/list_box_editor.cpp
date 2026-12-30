#include "precompiled.h"

#include "list_box_editor.h"

#include <algorithm>

#include "prompt.h"

namespace
{
	using namespace dialogs;

	enum : i32 { k_caption = 100 };

	ControlTemplate const editor_controls[] = {
		{ Kind::Text, k_caption, { 0, 0, 115, 8 }, 0, "" },
		{ Kind::PushButton, editor::k_list_box_new, { 0, 11, 24, 13 }, kNoTabStop, "New" },
		{ Kind::PushButton, editor::k_list_box_delete, { 26, 11, 34, 13 }, kNoTabStop, "Delete" },
		{ Kind::PushButton, editor::k_list_box_up, { 62, 11, 22, 13 }, kNoTabStop, "Up" },
		{ Kind::PushButton, editor::k_list_box_down, { 86, 11, 29, 13 }, kNoTabStop, "Down" },
		{ Kind::List, editor::k_list_box, { 0, 27, 115, 100 }, 0, "" },
	};
	DialogTemplate const editor_template = { 0, "List", 115, 127, kInside, "", editor_controls };
}

namespace editor
{

t_list_box_editor::t_list_box_editor()
	: Dialog(editor_template)
{
	onClick(k_list_box_new, &t_list_box_editor::EditNew);
	onClick(k_list_box_delete, &t_list_box_editor::on_delete);
	onClick(k_list_box_up, &t_list_box_editor::on_up);
	onClick(k_list_box_down, &t_list_box_editor::on_down);
	onKey(k_list_box, &t_list_box_editor::on_key);
	onMove(k_list_box, &t_list_box_editor::on_dragged);
	on(Event::Select, k_list_box, [this](i32, i32) {
		update();
		if (m_select_handler)
			m_select_handler();
		return true;
	});
	on(Event::DoubleClick, k_list_box, [this](i32, i32) { return StartEditing(); });
	GetListBoxPtr()->setDrag([](i32, i32) { return true; });
}

void t_list_box_editor::Initialize(Dialog& parent, i32 id)
{
	auto& placeholder = parent.control(id);
	auto& list = control(k_list_box);

	create(parent);
	setRect(placeholder.rect());
	placeAfter(placeholder);
	placeholder.remove();
	list.setRect({ 0, list.rect().y, rect().width, rect().height - list.rect().y });
	update();
}

void t_list_box_editor::SetWindowText(std::string const& text)
{
	control(k_caption).setText(text);
}

void t_list_box_editor::on_select(std::function<void()> handler)
{
	m_select_handler = std::move(handler);
}

void t_list_box_editor::EditNew()
{
	std::string text;

	if (!enter_text(text, "New", control(k_caption).text(), false))
		return;
	i32 index = GetListBoxPtr()->add(text);

	GetListBoxPtr()->select(index);
	OnItemAdded(index);
}

bool t_list_box_editor::DeleteItem(i32 nItem)
{
	if (!OnItemDelete(nItem))
		return false;
	GetListBoxPtr()->removeItem(nItem);
	GetListBoxPtr()->select(std::min(nItem, GetListBoxPtr()->count() - 1));
	update();
	return true;
}

void t_list_box_editor::MoveItem(i32 nOldIndex, i32 nNewIndex)
{
	std::string text = GetListBoxPtr()->itemText(nOldIndex);

	GetListBoxPtr()->removeItem(nOldIndex);
	GetListBoxPtr()->insert(nNewIndex, text);
	GetListBoxPtr()->select(nNewIndex);
	OnItemMoved(nOldIndex, nNewIndex, false);
}

void t_list_box_editor::OnItemAdded(i32)
{
	update();
}

void t_list_box_editor::OnItemMoved(i32, i32, bool)
{
	update();
}

bool t_list_box_editor::OnItemDelete(i32)
{
	return true;
}

void t_list_box_editor::on_delete()
{
	i32 index = GetListBoxPtr()->selected();

	if (index != -1)
		DeleteItem(index);
}

void t_list_box_editor::on_up()
{
	i32 index = GetListBoxPtr()->selected();

	if (index > 0)
		MoveItem(index, index - 1);
}

void t_list_box_editor::on_down()
{
	i32 index = GetListBoxPtr()->selected();

	if (index != -1 && index + 1 < GetListBoxPtr()->count())
		MoveItem(index, index + 1);
}

bool t_list_box_editor::on_key(KeyPress press)
{
	if (press.modifiers == kAlt && press.key == Key::Up)
		on_up();
	else if (press.modifiers == kAlt && press.key == Key::Down)
		on_down();
	else if (press.modifiers == 0 && press.key == Key::Insert)
		EditNew();
	else if (press.modifiers == 0 && press.key == Key::Delete)
		on_delete();
	else if ((press.modifiers & (kControl | kAlt)) == 0 && isCharacter(press.key))
		return StartEditing();
	else
		return false;
	return true;
}

void t_list_box_editor::on_dragged(i32 from, i32 to)
{
	OnItemMoved(from, to, true);
}

void t_list_box_editor::update()
{
	i32 index = GetListBoxPtr()->selected();

	control(k_list_box_delete).enable(index != -1);
	control(k_list_box_up).enable(index > 0);
	control(k_list_box_down).enable(index != -1 && index + 1 < GetListBoxPtr()->count());
}

}
