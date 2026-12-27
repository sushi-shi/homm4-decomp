/* The exports of binkw32.dll 1.0j, for its import library: LINK writes the library beside a DLL that has
   these functions, as it did for the maker of Bink. Nothing here is code of Bink. The names and the bytes
   of the arguments are those of the DLL that came with the game, in the order of the DLL's code.
   A name's place in the sorted table of the exports is its hint, which the import table of the game has. */

#define EXPORT __declspec(dllexport) void

EXPORT __stdcall radmalloc(int a) {}
EXPORT __stdcall radfree(int a) {}
EXPORT __stdcall ExpandBundleSizes(int a, int b) {}
EXPORT __stdcall ExpandBink(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l, int m, int n) {}
EXPORT __stdcall BinkBufferSetDirectDraw(int a, int b) {}
EXPORT __stdcall BinkIsSoftwareCursor(int a, int b) {}
EXPORT __stdcall BinkCheckCursor(int a, int b, int c, int d, int e) {}
EXPORT __stdcall BinkRestoreCursor(int a) {}
EXPORT __stdcall BinkBufferSetResolution(int a, int b, int c) {}
EXPORT __stdcall BinkBufferCheckWinPos(int a, int b, int c) {}
EXPORT __stdcall BinkBufferSetOffset(int a, int b, int c) {}
EXPORT __stdcall BinkBufferOpen(int a, int b, int c, int d) {}
EXPORT __stdcall BinkBufferClose(int a) {}
EXPORT __stdcall BinkBufferLock(int a) {}
EXPORT __stdcall BinkBufferUnlock(int a) {}
EXPORT __stdcall BinkBufferBlit(int a, int b, int c) {}
EXPORT __stdcall BinkBufferSetScale(int a, int b, int c) {}
EXPORT __stdcall BinkBufferSetHWND(int a, int b) {}
EXPORT __stdcall BinkBufferGetDescription(int a) {}
EXPORT __stdcall BinkBufferGetError(void) {}
EXPORT __stdcall BinkBufferClear(int a, int b) {}
EXPORT __stdcall BinkDDSurfaceType(int a) {}
EXPORT __stdcall BinkSetError(int a) {}
EXPORT __stdcall BinkGetError(void) {}
EXPORT __stdcall BinkSetSoundSystem(int a, int b) {}
EXPORT __stdcall BinkSetFrameRate(int a, int b) {}
EXPORT __stdcall BinkSetIOSize(int a) {}
EXPORT __stdcall BinkSetSimulate(int a) {}
EXPORT __stdcall BinkSetSoundTrack(int a) {}
EXPORT __stdcall BinkOpen(int a, int b) {}
EXPORT __stdcall BinkCopyToBuffer(int a, int b, int c, int d, int e, int f, int g) {}
EXPORT __stdcall BinkDoFrame(int a) {}
EXPORT __stdcall BinkNextFrame(int a) {}
EXPORT __stdcall BinkGetKeyFrame(int a, int b, int c) {}
EXPORT __stdcall BinkGoto(int a, int b, int c) {}
EXPORT __stdcall BinkClose(int a) {}
EXPORT __stdcall BinkWait(int a) {}
EXPORT __stdcall BinkPause(int a, int b) {}
EXPORT __stdcall BinkGetSummary(int a, int b) {}
EXPORT __stdcall BinkGetRealtime(int a, int b, int c) {}
EXPORT __stdcall BinkGetRects(int a, int b) {}
EXPORT __stdcall BinkService(int a) {}
EXPORT __stdcall BinkSetVolume(int a, int b) {}
EXPORT __stdcall BinkSetPan(int a, int b) {}
EXPORT __stdcall BinkLogoAddress(void) {}
EXPORT __stdcall BinkGetTrackType(int a, int b) {}
EXPORT __stdcall BinkGetTrackMaxSize(int a, int b) {}
EXPORT __stdcall BinkGetTrackID(int a, int b) {}
EXPORT __stdcall BinkOpenTrack(int a, int b) {}
EXPORT __stdcall BinkCloseTrack(int a) {}
EXPORT __stdcall BinkGetTrackData(int a, int b) {}
EXPORT __stdcall BinkSetVideoOnOff(int a, int b) {}
EXPORT __stdcall BinkSetSoundOnOff(int a, int b) {}
EXPORT __stdcall YUV_init(int a) {}
EXPORT __stdcall YUV_blit_32bpp(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l) {}
EXPORT __stdcall YUV_blit_32rbpp(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l) {}
EXPORT __stdcall YUV_blit_32abpp(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l, int m) {}
EXPORT __stdcall YUV_blit_32rabpp(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l, int m) {}
EXPORT __stdcall YUV_blit_24bpp(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l) {}
EXPORT __stdcall YUV_blit_24rbpp(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l) {}
EXPORT __stdcall YUV_blit_16bpp(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l) {}
EXPORT __stdcall YUV_blit_16a4bpp(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l, int m) {}
EXPORT __stdcall YUV_blit_16a1bpp(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l, int m) {}
EXPORT __stdcall YUV_blit_YUY2(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l) {}
EXPORT __stdcall YUV_blit_UYVY(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l) {}
EXPORT __stdcall YUV_blit_YV12(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k,
    int l, int m) {}
EXPORT __stdcall YUV_blit_32bpp_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l) {}
EXPORT __stdcall YUV_blit_32rbpp_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l) {}
EXPORT __stdcall YUV_blit_32abpp_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l, int m) {}
EXPORT __stdcall YUV_blit_32rabpp_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l, int m) {}
EXPORT __stdcall YUV_blit_24bpp_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l) {}
EXPORT __stdcall YUV_blit_24rbpp_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l) {}
EXPORT __stdcall YUV_blit_16bpp_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l) {}
EXPORT __stdcall YUV_blit_16a1bpp_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l, int m) {}
EXPORT __stdcall YUV_blit_16a4bpp_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l, int m) {}
EXPORT __stdcall YUV_blit_YUY2_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l) {}
EXPORT __stdcall YUV_blit_UYVY_mask(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j,
    int k, int l) {}
EXPORT __stdcall BinkOpenMiles(int a) {}
EXPORT __stdcall BinkOpenDirectSound(int a) {}
EXPORT __stdcall RADTimerRead(void) {}
