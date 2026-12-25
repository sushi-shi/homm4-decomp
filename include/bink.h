// The part of the Bink library (binkw32.dll) that the game uses.
//
// Evidence: written from the import table and the calls, not from the SDK. The names of the functions are proven, those of
// the members and constants follow the public documentation.
#ifndef BINK_H
#define BINK_H

struct BINKRECT
{
	int Left;
	int Top;
	int Width;
	int Height;
};

// An open film.
struct BINK
{
	unsigned int Width;
	unsigned int Height;
	unsigned int Frames;
	unsigned int FrameNum; // the first one is 1
	unsigned int LastFrameNum;
	unsigned int FrameRate; // pictures in FrameRateDiv seconds
	unsigned int FrameRateDiv;
	unsigned int ReadError;
	unsigned int OpenFlags;
	unsigned int BinkType;
	unsigned int Size;
	unsigned int FrameSize;
	unsigned int SndSize;
	BINKRECT     FrameRects[8]; // what the last picture changed
	int          NumRects;
};

struct BINKSUMMARY
{
	unsigned int Width;
	unsigned int Height;
	unsigned int TotalTime;
	unsigned int FileFrameRate;
	unsigned int FileFrameRateDiv;
	unsigned int FrameRate;
	unsigned int FrameRateDiv;
	unsigned int TotalOpenTime;
	unsigned int TotalFrames;
	unsigned int OtherStatistics[22]; // the library fills them in, the game asks for none of them
};

typedef void*(__stdcall* BINKSNDSYSOPEN)(unsigned int parameter);

// How to open a film.
#define BINKSNDTRACK 0x00004000   // with the sound track of BinkSetSoundTrack
#define BINKFILEHANDLE 0x00800000 // the name is the handle of an open file

// The kinds of pixels to copy to.
#define BINKSURFACE555 9
#define BINKSURFACE565 10
#define BINKSURFACE655 11
#define BINKSURFACE664 12

extern "C"
{
	__declspec(dllimport) void __stdcall  BinkClose(BINK* bink);
	__declspec(dllimport) int __stdcall   BinkCopyToBuffer(BINK* bink, void* buffer, int pitch, unsigned int height,
	                                                       unsigned int x, unsigned int y, unsigned int flags);
	__declspec(dllimport) int __stdcall   BinkDoFrame(BINK* bink);
	__declspec(dllimport) int __stdcall   BinkGetRects(BINK* bink, unsigned int flags);
	__declspec(dllimport) void __stdcall  BinkGetSummary(BINK* bink, BINKSUMMARY* summary);
	__declspec(dllimport) void __stdcall  BinkNextFrame(BINK* bink);
	__declspec(dllimport) BINK* __stdcall BinkOpen(char const* name, unsigned int flags);
	__declspec(dllimport) void* __stdcall BinkOpenDirectSound(unsigned int direct_sound);
	__declspec(dllimport) int __stdcall   BinkPause(BINK* bink, int pause);
	__declspec(dllimport) int __stdcall   BinkSetSoundSystem(BINKSNDSYSOPEN open, unsigned int parameter);
	__declspec(dllimport) void __stdcall  BinkSetSoundTrack(unsigned int track);
	__declspec(dllimport) void __stdcall  BinkSetVolume(BINK* bink, int volume);
	__declspec(dllimport) int __stdcall   BinkWait(BINK* bink); // not 0 while it is too early for the next picture
}

#define BinkSoundUseDirectSound(lpDS) BinkSetSoundSystem(BinkOpenDirectSound, (unsigned int)lpDS)

#endif
