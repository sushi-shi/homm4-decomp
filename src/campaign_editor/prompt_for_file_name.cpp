#include "stdafx.h"

#include "prompt_for_file_name.h"

#include <afxdlgs.h>

#include "owned_ptr.h"

VA(0x006186b0, 0x390)
bool prompt_for_file_name(std::string const& default_name, std::string const& filter_name,
                          std::string const& extension, bool is_open, std::string& path)
{
	DWORD       flags = is_open ? OFN_HIDEREADONLY | OFN_FILEMUSTEXIST : OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT;
	std::string filter = filter_name;

	filter += "|*";
	filter += extension;
	filter += "|";

	CString all_files_name;

	if (all_files_name.LoadString(AFX_IDS_ALLFILTER))
	{
		filter += all_files_name;
		filter += "|*.*|";
	}
	filter += "|";

	std::string         default_extension(extension, 1, std::string::npos);
	CFileDialog         dialog(is_open, default_extension.c_str(), NULL, flags, filter.c_str(), NULL);
	t_owned_array<char> file_name(new char[_MAX_PATH]);

	if (strlen(default_name.c_str()) < _MAX_PATH)
		strcpy(file_name.get(), default_name.c_str());
	else
		file_name[0] = '\0';
	dialog.m_ofn.lpstrFile = file_name.get();
	if (dialog.DoModal() != IDOK)
		return false;
	path = file_name.get();
	return true;
}
