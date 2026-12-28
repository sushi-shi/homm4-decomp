/* The editor's SmartHeap supplies the handlers that MFC expects alongside operator new. */
#include <afxwin.h>
#include <afxstat_.h>

int AFX_CDECL AfxNewHandler(size_t)
{
	AfxThrowMemoryException();
	return 0;
}

_PNH AFXAPI AfxSetNewHandler(_PNH handler)
{
	AFX_MODULE_THREAD_STATE* state = AfxGetModuleThreadState();
	_PNH previous = state->m_pfnNewHandler;

	state->m_pfnNewHandler = handler;
	return previous;
}
