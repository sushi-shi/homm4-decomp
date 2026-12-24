// The part of DirectPlay 8 that the game uses.
//
// Evidence: written from the calls and the public documentation, not from the SDK. The SDK of our toolchain is that of
// DirectX 7, which has no DirectPlay 8.
#ifndef DPLAY8_H
#define DPLAY8_H

#define NOMINMAX // std::min and std::max are used
#include <windows.h>
#include <ole2.h>

typedef DWORD DPNID;     // a player or a group
typedef DWORD DPNHANDLE; // an operation that is not finished

// Called for everything that happens, by threads of DirectPlay.
typedef HRESULT(WINAPI* PFNDPNMESSAGEHANDLER)(PVOID context, DWORD message_id, PVOID message);

extern "C"
{
	extern GUID const CLSID_DP8SP_IPX;
	extern GUID const CLSID_DP8SP_TCPIP;
	extern GUID const CLSID_DirectPlay8Address;
	extern GUID const CLSID_DirectPlay8Peer;
	extern GUID const IID_IDirectPlay8Address;
	extern GUID const IID_IDirectPlay8Peer;
}

// The parts of an address and their types.
#define DPNA_DATATYPE_STRING 0x00000001
#define DPNA_DATATYPE_DWORD  0x00000002
#define DPNA_KEY_HOSTNAME    L"hostname"
#define DPNA_KEY_PORT        L"port"

#define DPN_MSGID_OFFSET              0xFFFF0000
#define DPN_MSGID_ASYNC_OP_COMPLETE   (DPN_MSGID_OFFSET | 0x0003)
#define DPN_MSGID_CONNECT_COMPLETE    (DPN_MSGID_OFFSET | 0x0005)
#define DPN_MSGID_CREATE_PLAYER       (DPN_MSGID_OFFSET | 0x0007)
#define DPN_MSGID_DESTROY_PLAYER      (DPN_MSGID_OFFSET | 0x0009)
#define DPN_MSGID_ENUM_HOSTS_QUERY    (DPN_MSGID_OFFSET | 0x000A)
#define DPN_MSGID_ENUM_HOSTS_RESPONSE (DPN_MSGID_OFFSET | 0x000B)
#define DPN_MSGID_HOST_MIGRATE        (DPN_MSGID_OFFSET | 0x000D)
#define DPN_MSGID_INDICATE_CONNECT    (DPN_MSGID_OFFSET | 0x000E)
#define DPN_MSGID_RECEIVE             (DPN_MSGID_OFFSET | 0x0011)
#define DPN_MSGID_TERMINATE_SESSION   (DPN_MSGID_OFFSET | 0x0016)

#define MAKE_DPNHRESULT(code) MAKE_HRESULT(1, 0x15, ((code) + 0x8000))

#define DPNSUCCESS_PENDING             MAKE_HRESULT(0, 0x15, 0x800E)
#define DPNERR_BUFFERTOOSMALL          MAKE_DPNHRESULT(0x100)
#define DPNERR_HOSTREJECTEDCONNECTION  MAKE_DPNHRESULT(0x260)
#define DPNERR_INVALIDPASSWORD         MAKE_DPNHRESULT(0x410)

#define DPN_OK S_OK

#define DPNCANCEL_ALL_OPERATIONS 0x00008000
#define DPNINFO_NAME             0x0001
#define DPNENUMHOSTS_OKTOQUERYFORADDRESSING 0x0001
#define DPNHOST_OKTOQUERYFORADDRESSING 0x0001
#define DPNCONNECT_OKTOQUERYFORADDRESSING 0x0001
#define DPNPLAYER_LOCAL          0x0002
#define DPNPLAYER_HOST           0x0004
#define DPNSEND_GUARANTEED       0x0008
#define DPNSEND_NOLOOPBACK       0x0020
#define DPNSEND_PRIORITY_HIGH    0x0080
#define DPNSEND_SYNC             0x80000000
#define DPNSESSION_MIGRATE_HOST  0x0004
#define DPNSESSION_REQUIREPASSWORD 0x0080
#define DPNSETPEERINFO_SYNC      0x80000000

typedef struct _DPN_APPLICATION_DESC
{
	DWORD  dwSize;
	DWORD  dwFlags;
	GUID   guidInstance;
	GUID   guidApplication;
	DWORD  dwMaxPlayers;
	DWORD  dwCurrentPlayers;
	WCHAR* pwszSessionName;
	WCHAR* pwszPassword;
	PVOID  pvReservedData;
	DWORD  dwReservedDataSize;
	PVOID  pvApplicationReservedData;
	DWORD  dwApplicationReservedDataSize;
} DPN_APPLICATION_DESC;

typedef struct _DPN_BUFFER_DESC
{
	DWORD dwBufferSize;
	BYTE* pBufferData;
} DPN_BUFFER_DESC;

typedef struct _DPN_PLAYER_INFO
{
	DWORD dwSize;
	DWORD dwInfoFlags;
	PWSTR pwszName;
	PVOID pvData;
	DWORD dwDataSize;
	DWORD dwPlayerFlags;
} DPN_PLAYER_INFO;

typedef struct _DPN_SERVICE_PROVIDER_INFO DPN_SERVICE_PROVIDER_INFO;
typedef struct _DPN_CAPS DPN_CAPS;
typedef struct _DPN_CONNECTION_INFO DPN_CONNECTION_INFO;
typedef struct _DPN_GROUP_INFO DPN_GROUP_INFO;
typedef struct _DPN_SECURITY_CREDENTIALS DPN_SECURITY_CREDENTIALS;
typedef struct _DPN_SECURITY_DESC DPN_SECURITY_DESC;

typedef struct _DPNMSG_ASYNC_OP_COMPLETE
{
	DWORD     dwSize;
	DPNHANDLE hAsyncOp;
	PVOID     pvUserContext;
	HRESULT   hResultCode;
} DPNMSG_ASYNC_OP_COMPLETE;

typedef struct _DPNMSG_CONNECT_COMPLETE
{
	DWORD     dwSize;
	DPNHANDLE hAsyncOp;
	PVOID     pvUserContext;
	HRESULT   hResultCode;
	PVOID     pvApplicationConnectReplyData;
	DWORD     dwApplicationConnectReplyDataSize;
} DPNMSG_CONNECT_COMPLETE;

typedef struct _DPNMSG_CREATE_PLAYER
{
	DWORD dwSize;
	DPNID dpnidPlayer;
	PVOID pvPlayerContext;
} DPNMSG_CREATE_PLAYER;

typedef struct _DPNMSG_DESTROY_PLAYER
{
	DWORD dwSize;
	DPNID dpnidPlayer;
	PVOID pvPlayerContext;
	DWORD dwReason;
} DPNMSG_DESTROY_PLAYER;

struct IDirectPlay8Address;

typedef struct _DPNMSG_ENUM_HOSTS_RESPONSE
{
	DWORD                       dwSize;
	IDirectPlay8Address*        pAddressSender;
	IDirectPlay8Address*        pAddressDevice;
	DPN_APPLICATION_DESC const* pApplicationDescription;
	PVOID                       pvResponseData;
	DWORD                       dwResponseDataSize;
	PVOID                       pvUserContext;
	DWORD                       dwRoundTripLatencyMS;
} DPNMSG_ENUM_HOSTS_RESPONSE;

typedef struct _DPNMSG_HOST_MIGRATE
{
	DWORD dwSize;
	DPNID dpnidNewHost;
	PVOID pvPlayerContext;
} DPNMSG_HOST_MIGRATE;

typedef struct _DPNMSG_RECEIVE
{
	DWORD     dwSize;
	DPNID     dpnidSender;
	PVOID     pvPlayerContext;
	BYTE*     pReceiveData;
	DWORD     dwReceiveDataSize;
	DPNHANDLE hBufferHandle;
} DPNMSG_RECEIVE;

typedef struct _DPNMSG_TERMINATE_SESSION
{
	DWORD   dwSize;
	HRESULT hResultCode;
	PVOID   pvTerminateData;
	DWORD   dwTerminateDataSize;
} DPNMSG_TERMINATE_SESSION;

#undef INTERFACE
#define INTERFACE IDirectPlay8Address
DECLARE_INTERFACE_(IDirectPlay8Address, IUnknown)
{
	STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID * ppvObj) PURE;
	STDMETHOD_(ULONG, AddRef)(THIS) PURE;
	STDMETHOD_(ULONG, Release)(THIS) PURE;
	STDMETHOD(BuildFromURLW)(THIS_ WCHAR * pwszSourceURL) PURE;
	STDMETHOD(BuildFromURLA)(THIS_ CHAR * pszSourceURL) PURE;
	STDMETHOD(Duplicate)(THIS_ IDirectPlay8Address * *ppdpaNewAddress) PURE;
	STDMETHOD(SetEqual)(THIS_ IDirectPlay8Address * pdpaAddress) PURE;
	STDMETHOD(IsEqual)(THIS_ IDirectPlay8Address * pdpaAddress) PURE;
	STDMETHOD(Clear)(THIS) PURE;
	STDMETHOD(GetURLW)(THIS_ WCHAR * pwszURL, DWORD * pdwNumChars) PURE;
	STDMETHOD(GetURLA)(THIS_ CHAR * pszURL, DWORD * pdwNumChars) PURE;
	STDMETHOD(GetSP)(THIS_ GUID * pguidSP) PURE;
	STDMETHOD(GetUserData)(THIS_ LPVOID pvUserData, DWORD * pdwBufferSize) PURE;
	STDMETHOD(SetSP)(THIS_ GUID const* const pguidSP) PURE;
	STDMETHOD(SetUserData)(THIS_ void const* const pvUserData, DWORD const dwDataSize) PURE;
	STDMETHOD(GetNumComponents)(THIS_ DWORD * pdwNumComponents) PURE;
	STDMETHOD(GetComponentByName)(THIS_ WCHAR const* const pwszName, LPVOID pvBuffer, DWORD * pdwBufferSize, DWORD * pdwDataType) PURE;
	STDMETHOD(GetComponentByIndex)(THIS_ DWORD const dwComponentID, WCHAR * pwszName, DWORD * pdwNameLen, void* pvBuffer, DWORD* pdwBufferSize, DWORD* pdwDataType) PURE;
	STDMETHOD(AddComponent)(THIS_ WCHAR const* const pwszName, void const* const lpvData, DWORD const dwDataSize, DWORD const dwDataType) PURE;
	STDMETHOD(GetDevice)(THIS_ GUID * pguidDevice) PURE;
	STDMETHOD(SetDevice)(THIS_ GUID const* const pguidDevice) PURE;
	STDMETHOD(BuildFromDPADDRESS)(THIS_ LPVOID pvAddress, DWORD dwDataSize) PURE;
};

struct IDirectPlay8LobbiedApplication;

#undef INTERFACE
#define INTERFACE IDirectPlay8Peer
DECLARE_INTERFACE_(IDirectPlay8Peer, IUnknown)
{
	STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID * ppvObj) PURE;
	STDMETHOD_(ULONG, AddRef)(THIS) PURE;
	STDMETHOD_(ULONG, Release)(THIS) PURE;
	STDMETHOD(Initialize)(THIS_ PVOID const pvUserContext, PFNDPNMESSAGEHANDLER const pfn, DWORD const dwFlags) PURE;
	STDMETHOD(EnumServiceProviders)(THIS_ GUID const* const pguidServiceProvider, GUID const* const pguidApplication, DPN_SERVICE_PROVIDER_INFO* const pSPInfoBuffer, DWORD* const pcbEnumData, DWORD* const pcReturned, DWORD const dwFlags) PURE;
	STDMETHOD(CancelAsyncOperation)(THIS_ DPNHANDLE const hAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(Connect)(THIS_ DPN_APPLICATION_DESC const* const pdnAppDesc, IDirectPlay8Address* const pHostAddr, IDirectPlay8Address* const pDeviceInfo, DPN_SECURITY_DESC const* const pdnSecurity, DPN_SECURITY_CREDENTIALS const* const pdnCredentials, void const* const pvUserConnectData, DWORD const dwUserConnectDataSize, void* const pvPlayerContext, void* const pvAsyncContext, DPNHANDLE* const phAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(SendTo)(THIS_ DPNID const dpnid, DPN_BUFFER_DESC const* const prgBufferDesc, DWORD const cBufferDesc, DWORD const dwTimeOut, void* const pvAsyncContext, DPNHANDLE* const phAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(GetSendQueueInfo)(THIS_ DPNID const dpnid, DWORD* const pdwNumMsgs, DWORD* const pdwNumBytes, DWORD const dwFlags) PURE;
	STDMETHOD(Host)(THIS_ DPN_APPLICATION_DESC const* const pdnAppDesc, IDirectPlay8Address * *const prgpDeviceInfo, DWORD const cDeviceInfo, DPN_SECURITY_DESC const* const pdpSecurity, DPN_SECURITY_CREDENTIALS const* const pdpCredentials, void* const pvPlayerContext, DWORD const dwFlags) PURE;
	STDMETHOD(GetApplicationDesc)(THIS_ DPN_APPLICATION_DESC* const pAppDescBuffer, DWORD* const pcbDataSize, DWORD const dwFlags) PURE;
	STDMETHOD(SetApplicationDesc)(THIS_ DPN_APPLICATION_DESC const* const pad, DWORD const dwFlags) PURE;
	STDMETHOD(CreateGroup)(THIS_ DPN_GROUP_INFO const* const pdpnGroupInfo, void* const pvGroupContext, void* const pvAsyncContext, DPNHANDLE* const phAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(DestroyGroup)(THIS_ DPNID const idGroup, PVOID const pvAsyncContext, DPNHANDLE* const phAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(AddPlayerToGroup)(THIS_ DPNID const idGroup, DPNID const idClient, PVOID const pvAsyncContext, DPNHANDLE* const phAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(RemovePlayerFromGroup)(THIS_ DPNID const idGroup, DPNID const idClient, PVOID const pvAsyncContext, DPNHANDLE* const phAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(SetGroupInfo)(THIS_ DPNID const dpnid, DPN_GROUP_INFO* const pdpnGroupInfo, PVOID const pvAsyncContext, DPNHANDLE* const phAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(GetGroupInfo)(THIS_ DPNID const dpnid, DPN_GROUP_INFO* const pdpnGroupInfo, DWORD* const pdwSize, DWORD const dwFlags) PURE;
	STDMETHOD(EnumPlayersAndGroups)(THIS_ DPNID* const prgdpnid, DWORD* const pcdpnid, DWORD const dwFlags) PURE;
	STDMETHOD(EnumGroupMembers)(THIS_ DPNID const dpnid, DPNID* const prgdpnid, DWORD* const pcdpnid, DWORD const dwFlags) PURE;
	STDMETHOD(SetPeerInfo)(THIS_ DPN_PLAYER_INFO const* const pdpnPlayerInfo, PVOID const pvAsyncContext, DPNHANDLE* const phAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(GetPeerInfo)(THIS_ DPNID const dpnid, DPN_PLAYER_INFO* const pdpnPlayerInfo, DWORD* const pdwSize, DWORD const dwFlags) PURE;
	STDMETHOD(GetPeerAddress)(THIS_ DPNID const dpnid, IDirectPlay8Address * *const pAddress, DWORD const dwFlags) PURE;
	STDMETHOD(GetLocalHostAddresses)(THIS_ IDirectPlay8Address * *const prgpAddress, DWORD* const pcAddress, DWORD const dwFlags) PURE;
	STDMETHOD(Close)(THIS_ DWORD const dwFlags) PURE;
	STDMETHOD(EnumHosts)(THIS_ DPN_APPLICATION_DESC const* const pApplicationDesc, IDirectPlay8Address* const pAddrHost, IDirectPlay8Address* const pDeviceInfo, PVOID const pUserEnumData, DWORD const dwUserEnumDataSize, DWORD const dwEnumCount, DWORD const dwRetryInterval, DWORD const dwTimeOut, PVOID const pvUserContext, DPNHANDLE* const pAsyncHandle, DWORD const dwFlags) PURE;
	STDMETHOD(DestroyPeer)(THIS_ DPNID const dpnidClient, void const* const pvDestroyData, DWORD const dwDestroyDataSize, DWORD const dwFlags) PURE;
	STDMETHOD(ReturnBuffer)(THIS_ DPNHANDLE const hBufferHandle, DWORD const dwFlags) PURE;
	STDMETHOD(GetPlayerContext)(THIS_ DPNID const dpnid, PVOID* const ppvPlayerContext, DWORD const dwFlags) PURE;
	STDMETHOD(GetGroupContext)(THIS_ DPNID const dpnid, PVOID* const ppvGroupContext, DWORD const dwFlags) PURE;
	STDMETHOD(GetCaps)(THIS_ DPN_CAPS* const pdpCaps, DWORD const dwFlags) PURE;
	STDMETHOD(SetCaps)(THIS_ DPN_CAPS const* const pdpCaps, DWORD const dwFlags) PURE;
	STDMETHOD(SetSPCaps)(THIS_ GUID const* const pguidSP, void const* const pdpspCaps, DWORD const dwFlags) PURE;
	STDMETHOD(GetSPCaps)(THIS_ GUID const* const pguidSP, void* const pdpspCaps, DWORD const dwFlags) PURE;
	STDMETHOD(GetConnectionInfo)(THIS_ DPNID const dpnid, DPN_CONNECTION_INFO* const pdpConnectionInfo, DWORD const dwFlags) PURE;
	STDMETHOD(RegisterLobby)(THIS_ DPNHANDLE const dpnHandle, IDirectPlay8LobbiedApplication* const pIDP8LobbiedApplication, DWORD const dwFlags) PURE;
	STDMETHOD(TerminateSession)(THIS_ void* const pvTerminateData, DWORD const dwTerminateDataSize, DWORD const dwFlags) PURE;
};
#undef INTERFACE

#endif
