/*
 * A placeholder: four C files of GameSpy's library are missing, of which the program keeps nothing but the rest of the .bss.
 *
 * The linker looks for them in this order and drops what nobody uses.
 */
#pragma comment(linker, "/include:_strncpy")
#pragma comment(linker, "/include:__strdup")
#pragma comment(linker, "/include:_tolower")
#pragma comment(linker, "/include:_strchr")
#pragma comment(linker, "/include:_qsort")
#pragma comment(linker, "/include:_strdup")
#pragma comment(linker, "/include:_send@16")
#pragma comment(linker, "/include:_recv@16")
#pragma comment(linker, "/include:___WSAFDIsSet@8")

char g_rest[1820] = {0};
