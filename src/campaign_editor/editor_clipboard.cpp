#include "stdafx.h"

#include "editor_clipboard.h"

#include <afxadv.h>

#include <exception>

#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "expansion_version_visitor.h"
#include "installed_expansion.h"
#include "mfc_file_buffer.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 3;

	class t_clipboard_closer
	{
	public:
		VA(0x00571df0, 0x6)
		~t_clipboard_closer()
		{
			CloseClipboard();
		}
	};

	// Retail bug: the reference is to the parameter of the constructor. It goes well because both
	// are inline.
	class t_global_unlocker
	{
	public:
		t_global_unlocker(HGLOBAL handle)
			: m_handle(handle)
		{
		}
		VA(0x005720b0, 0xc)
		~t_global_unlocker()
		{
			GlobalUnlock(m_handle);
		}

	private:
		HGLOBAL const& m_handle;
	};
}

// Evidence: the compiler gives t_clipboard_closer, which has no members, a place on the stack that
// depends on the names of the local variables. Ours are chosen so that it is the original's.
VA(0x00571c70, 0x176)
bool copy_to_clipboard(CWnd& window, t_editor_adv_object const& object, unsigned int format)
{
	if (get_installed_expansion() < 2)
		return false;

	try
	{
		if (!window.OpenClipboard())
			return false;

		t_clipboard_closer clipboard_closer;

		if (!EmptyClipboard())
			return false;

		CSharedFile       shared_file;
		t_mfc_file_buffer stream(shared_file);

		put<int>(stream, k_version);
		if (!write_editor_adv_object(stream, object))
			return false;
		if (stream.pubsync() == -1)
			return false;
		if (SetClipboardData(format, shared_file.Detach()) == NULL)
			return false;
		return true;
	}
	catch (std::exception const&)
	{
	}
	catch (CException* exception)
	{
		exception->Delete();
	}
	return false;
}

VA(0x00571e00, 0x2a5)
std::auto_ptr<t_editor_adv_object> paste_from_clipboard(CWnd& window, t_adv_object_source source, unsigned int format)
{
	if (get_installed_expansion() < 2)
		return std::auto_ptr<t_editor_adv_object>(NULL);

	try
	{
		if (!window.OpenClipboard())
			return std::auto_ptr<t_editor_adv_object>(NULL);

		t_clipboard_closer clipboard_closer;
		HGLOBAL            global = GetClipboardData(format);

		if (global == NULL)
			return std::auto_ptr<t_editor_adv_object>(NULL);

		int   size = GlobalSize(global);
		void* data = GlobalLock(global);

		if (data == NULL)
			return std::auto_ptr<t_editor_adv_object>(NULL);

		t_global_unlocker lock(global);
		CMemFile          mem_file;

		mem_file.Attach(static_cast<BYTE*>(data), size);

		t_mfc_file_buffer                  file_buffer(mem_file);
		int                                version = get<int>(file_buffer);
		std::auto_ptr<t_editor_adv_object> object = read_editor_adv_object(file_buffer, source, version);

		if (object.get() == NULL)
			return std::auto_ptr<t_editor_adv_object>(NULL);

		t_expansion_version_visitor visitor;

		if (!visitor.is_supported(*object))
			return std::auto_ptr<t_editor_adv_object>(NULL);
		return object;
	}
	catch (std::exception const&)
	{
		return std::auto_ptr<t_editor_adv_object>(NULL);
	}
	catch (CException* exception)
	{
		exception->Delete();
		return std::auto_ptr<t_editor_adv_object>(NULL);
	}
}
