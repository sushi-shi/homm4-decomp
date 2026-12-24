// The part of the Miles Sound System (Mss32.dll) that the game uses.
//
// Evidence: written from the import table, the calls and the public documentation, not from the SDK. The debug map
// proves the types of the functions and the name of RIB_INTERFACE_ENTRY.
#ifndef MSS_H
#define MSS_H

// Handles and tokens are numbers.
typedef long          HASISTREAM; // a stream of an ASI codec
typedef unsigned long HPROVIDER;  // a codec or another module
typedef unsigned long HATTRIB;    // an attribute or a preference of a module
typedef long          ASIRESULT;

// Called by a codec when it needs more data. An offset of -1 means that the data follows the last.
typedef long(__stdcall* AILASIFETCHCB)(unsigned long user, void* data, long size, long offset);

typedef char*(__stdcall* ASI_ERROR)();
typedef long(__stdcall* ASI_STREAM_ATTRIBUTE)(HASISTREAM stream, HATTRIB attribute);
typedef HASISTREAM(__stdcall* ASI_STREAM_OPEN)(unsigned long user, AILASIFETCHCB callback, unsigned long total_size);
typedef ASIRESULT(__stdcall* ASI_STREAM_SEEK)(HASISTREAM stream, long offset);
typedef ASIRESULT(__stdcall* ASI_STREAM_CLOSE)(HASISTREAM stream);
typedef long(__stdcall* ASI_STREAM_PROCESS)(HASISTREAM stream, void* buffer, long size);
typedef long(__stdcall* ASI_STREAM_SET_PREFERENCE)(HASISTREAM stream, HATTRIB preference, void const* value);

enum RIB_ENTRY_TYPE
{
	RIB_FUNCTION = 0,
	RIB_PREFERENCE = 2
};

enum RIB_DATA_SUBTYPE
{
	RIB_NONE = 0
};

// Names something that a module offers. The library stores its address or handle where token points.
struct RIB_INTERFACE_ENTRY
{
	RIB_ENTRY_TYPE   type;
	char*            entry_name;
	void*            token;
	RIB_DATA_SUBTYPE subtype;
};

extern "C"
{
	__declspec(dllimport) long __stdcall AIL_startup();
	__declspec(dllimport) void __stdcall AIL_shutdown();

	__declspec(dllimport) HPROVIDER __stdcall RIB_find_files_provider(char const* interface_name, char const* property_1,
		char const* file_name_1, char const* property_2, char const* file_name_2);
	__declspec(dllimport) long __stdcall RIB_request_interface(HPROVIDER provider, char const* interface_name,
		long entry_count, RIB_INTERFACE_ENTRY const* entries);

	// Lies in the import library: shuts the library down at the end of the program.
	int MSS_auto_cleanup();
}

#define AIL_startup() (MSS_auto_cleanup(), AIL_startup())

#define RIB_request(provider, interface_name, entries) \
	RIB_request_interface(provider, interface_name, sizeof(entries) / sizeof(entries[0]), entries)

#endif
