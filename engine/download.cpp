#ifndef HW_ENGINE
// The dedicated engine has no HTTP download queue.
extern "C" void CL_HTTPUpdate( void )
{
}
#else

#include <algorithm>
#include <steam/steam_api.h>
#include "quakedef.h"
#include "download.h"
#include "vgui/VGUI.h"
#include "vgui_intwrap2.h"
#include "tier1/utlrbtree.h"
#include "utllinkedlist.h"
#include "UtlVector.h"
#include "UtlBuffer.h"
#include "shared_util.h"
#include "../common/stricmp.h"

enum { BufferSize = 1024 };

enum HTTPStatus
{
	HTTP_CONNECTING = 0,
	HTTP_FETCH = 1,
	HTTP_DONE = 2,
	HTTP_ABORTED = 3,
	HTTP_ERROR = 4,
};


enum HTTPError
{
	HTTP_ERROR_NONE = 0,
	HTTP_ERROR_ZERO_LENGTH_FILE = 1,
	HTTP_ERROR_CONNECTION_CLOSED = 2,
	HTTP_ERROR_INVALID_URL = 3,
	HTTP_ERROR_INVALID_PROTOCOL = 4,
	HTTP_ERROR_CANT_BIND_SOCKET = 5,
	HTTP_ERROR_CANT_CONNECT = 6,
	HTTP_ERROR_NO_HEADERS = 7,
	HTTP_ERROR_FILE_NONEXISTENT = 8,
	HTTP_ERROR_API = 9,
	HTTP_ERROR_MAX = 10,
};


typedef struct
{
	HTTPStatus status;
	HTTPError error;
	char baseURL[BufferSize];
	char gamePath[BufferSize];
	char serverURL[BufferSize];
	HTTPRequestHandle hOpenResource;
} RequestContext;

template< class T, class P >
class CMultipleCallResults : private CCallbackBase
{
public:
	typedef void (T::*func_t)( P *, bool );

	CMultipleCallResults( T *pObj, func_t func ) : m_pObj( pObj ), m_Func( func )
	{
		SetDefLessFunc( m_mapAPICalls );
		m_iCallback = P::k_iCallback;
	}

	void AddCall( SteamAPICall_t hAPICall )
	{
		m_mapAPICalls.Insert( hAPICall );
		SteamAPI_RegisterCallResult( this, hAPICall );
	}

	unsigned int GetNumActive( void ) const
	{
		return m_mapAPICalls.Count();
	}

	void RemoveCall( SteamAPICall_t hAPICall )
	{
		if ( m_mapAPICalls.Remove( hAPICall ) )
			SteamAPI_UnregisterCallResult( this, hAPICall );
	}

	~CMultipleCallResults( void )
	{
		for ( int i = 0; i < m_mapAPICalls.MaxElement(); ++i )
		{
			if ( m_mapAPICalls.IsValidIndex( i ) )
				SteamAPI_UnregisterCallResult( this, m_mapAPICalls.Element( i ) );
		}
	}

private:
	virtual void Run( void *pvParam )
	{
		( m_pObj->*m_Func )( (P *)pvParam, false );
	}

	virtual void Run( void *pvParam, bool bIOFailure, SteamAPICall_t hSteamAPICall )
	{
		if ( m_mapAPICalls.Remove( hSteamAPICall ) )
			( m_pObj->*m_Func )( (P *)pvParam, bIOFailure );
	}

	virtual int GetCallbackSizeBytes( void ) { return sizeof( P ); }

	CUtlRBTree<SteamAPICall_t> m_mapAPICalls;
	T *m_pObj;
	func_t m_Func;
};

class DownloadManager
{
public:
	DownloadManager( void );
	~DownloadManager( void );
	void Queue( const char *baseURL, const char *gamePath );
	void Stop( void ) { Reset(); }
	int GetQueueSize( void ) { return m_queuedRequests.Count(); }
	void ClearDownloads( void );
	void Update( void );
	bool HasMapBeenDownloadedFromServer( const char *serverMapName );
	void MarkMapAsDownloadedFromServer( const char *serverMapName );

private:
	void OnHTTPRequestCompleted( HTTPRequestCompleted_t *pCallback, bool bIOFailure );
	void Reset( void );
	void CheckActiveDownload( void );
	void StartNewDownload( void );

	CMultipleCallResults<DownloadManager, HTTPRequestCompleted_t> m_HTTPRequestCompleted;
	CUtlVector<RequestContext *> m_queuedRequests;
	CUtlLinkedList<RequestContext *> m_activeRequest;
	int m_lastPercent;
	int m_totalRequests;
	typedef CUtlVector<char *> StrVector;
	StrVector m_downloadedMaps;
};

static DownloadManager TheDownloadManager;

DownloadManager::DownloadManager( void )
	: m_HTTPRequestCompleted( this, &DownloadManager::OnHTTPRequestCompleted )
{
	m_activeRequest = CUtlLinkedList<RequestContext *>();
	m_lastPercent = 0;
	m_totalRequests = 0;
}

DownloadManager::~DownloadManager( void )
{
	Reset();
	for ( int i = 0; i < m_downloadedMaps.Count(); ++i )
		delete[] m_downloadedMaps[i];
	m_downloadedMaps.RemoveAll();
}

bool DownloadManager::HasMapBeenDownloadedFromServer( const char *serverMapName )
{
	if ( !serverMapName )
		return false;
	for ( int i = 0; i < m_downloadedMaps.Count(); ++i )
	{
		const char *oldServerMapName = m_downloadedMaps[i];
		if ( oldServerMapName && !stricmp( serverMapName, oldServerMapName ) )
			return true;
	}
	return false;
}

void DownloadManager::ClearDownloads( void )
{
	for ( int i = 0; i < m_downloadedMaps.Count(); ++i )
		delete[] m_downloadedMaps[i];
	m_downloadedMaps.RemoveAll();
}

void DownloadManager::MarkMapAsDownloadedFromServer( const char *serverMapName )
{
	if ( !serverMapName )
		return;

	if ( !HasMapBeenDownloadedFromServer( serverMapName ) )
	{
		m_downloadedMaps.AddToTail( CloneString( serverMapName ) );
	}
}

void DownloadManager::Queue( const char *baseURL, const char *gamePath )
{
	if ( cls.servername && !strcmp( "local", cls.servername ) )
		return;
	++m_totalRequests;
	RequestContext *rc = new RequestContext;
	m_queuedRequests.AddToTail( rc );
	memset( rc, 0, sizeof( *rc ) );
	rc->status = HTTP_CONNECTING;
	snprintf( rc->baseURL, sizeof( rc->baseURL ), "%s", baseURL );
	snprintf( rc->gamePath, sizeof( rc->gamePath ), "%s", gamePath );
	snprintf( rc->serverURL, sizeof( rc->serverURL ), "%s", NET_AdrToString( cls.netchan.remote_address ) );
}

void DownloadManager::Reset( void )
{
	if ( m_activeRequest.Count() )
	{
		for ( int i = m_activeRequest.Head(); i != m_activeRequest.InvalidIndex(); i = m_activeRequest.Next( i ) )
		{
			Con_DPrintf( "Aborting download of %s\n", m_activeRequest[i]->gamePath );
			SteamHTTP()->ReleaseHTTPRequest( m_activeRequest[i]->hOpenResource );
			delete m_activeRequest[i];
		}
		m_activeRequest.RemoveAll();
		StopLoadingProgressBar();
	}
	for ( int i = 0; i < m_queuedRequests.Count(); ++i )
		delete m_queuedRequests[i];
	m_queuedRequests.RemoveAll();
	m_lastPercent = 0;
	m_totalRequests = 0;
}

void DownloadManager::CheckActiveDownload( void )
{
	float flPercentDone = 0;
	float flTotalPercent = 0;
	CUtlVector<int> vecDeleteList;
	bool bCompletedRequest = false;

	for ( int i = m_activeRequest.Head(); i != m_activeRequest.InvalidIndex(); i = m_activeRequest.Next( i ) )
	{
		switch ( m_activeRequest[i]->status )
		{
		case HTTP_DONE:
			bCompletedRequest = true;
			if ( m_activeRequest[i]->hOpenResource )
			{
				SetSecondaryProgressBarText( m_activeRequest[i]->gamePath );
				vecDeleteList.AddToTail( i );
			}
			break;

		case HTTP_ERROR:
			bCompletedRequest = true;
			if ( m_activeRequest[i] )
				vecDeleteList.AddToTail( i );
			break;

		case HTTP_FETCH:
			SetSecondaryProgressBarText( m_activeRequest[i]->gamePath );
			if ( m_activeRequest[i]->hOpenResource )
			{
				float flNewPercent = 0;
				SteamHTTP()->GetHTTPDownloadProgressPct( m_activeRequest[i]->hOpenResource, &flNewPercent );
				flTotalPercent += 1;
				flPercentDone += flNewPercent * 0.01f;
			}
			break;
		}
	}
	if ( flTotalPercent > 0 )
		flPercentDone = flPercentDone / flTotalPercent * 100;
	if ( flPercentDone != m_lastPercent )
	{
		m_lastPercent = (int)flPercentDone;
		SetSecondaryProgressBar( m_lastPercent * 0.01f );
	}
	for ( int idel = 0; idel < vecDeleteList.Count(); ++idel )
	{
		delete m_activeRequest[vecDeleteList[idel]];
		m_activeRequest.Remove( vecDeleteList[idel] );
	}
	if ( bCompletedRequest && !m_activeRequest.Count() && !m_queuedRequests.Count() )
	{
		StopLoadingProgressBar();
		Cbuf_AddText( "retry\n" );
	}
}


void DownloadManager::StartNewDownload( void )
{
	if ( !m_queuedRequests.Count() || !SteamHTTP() )
		return;

	while ( m_queuedRequests.Count() && m_activeRequest.Count() < 5 )
	{
		int idx = m_activeRequest.AddToTail( m_queuedRequests[0] );
		m_queuedRequests.Remove( 0 );

		ContinueLoadingProgressBar( "Http", m_totalRequests - m_queuedRequests.Count(), 0 );
		SetLoadingProgressBarStatusText( "#GameUI_VerifyingAndDownloading" );
		SetSecondaryProgressBarText( m_activeRequest[idx]->gamePath );
		SetSecondaryProgressBar( 0 );

		Con_DPrintf( "Requesting HTTP download of %s%s.\n", m_activeRequest[idx]->baseURL, m_activeRequest[idx]->gamePath );
		m_lastPercent = 0;
		char fullURL[BufferSize * 2];
		DWORD fullURLLength = sizeof( fullURL );
		// The original snprintf call passes fullURL again after both %s arguments.
		snprintf( fullURL, fullURLLength, "%s%s", m_activeRequest[idx]->baseURL, m_activeRequest[idx]->gamePath, fullURL );
		fullURL[fullURLLength - 1] = 0;
		for ( size_t i = 0; i < fullURLLength && fullURL[i]; ++i )
		{
			if ( fullURL[i] == '\\' )
				fullURL[i] = '/';
		}

		m_activeRequest[idx]->hOpenResource = SteamHTTP()->CreateHTTPRequest( k_EHTTPMethodGET, fullURL );
		SteamHTTP()->SetHTTPRequestHeaderValue( m_activeRequest[idx]->hOpenResource, "Cache-Control", "no-cache" );
		SteamHTTP()->SetHTTPRequestHeaderValue( m_activeRequest[idx]->hOpenResource, "User-Agent", "Half-Life" );
		SteamHTTP()->SetHTTPRequestContextValue( m_activeRequest[idx]->hOpenResource, idx );

		SteamAPICall_t hSteamAPICall;
		if ( SteamHTTP()->SendHTTPRequest( m_activeRequest[idx]->hOpenResource, &hSteamAPICall ) )
		{
			m_HTTPRequestCompleted.AddCall( hSteamAPICall );
			m_activeRequest[idx]->status = HTTP_FETCH;
		}
		else
		{
			SteamHTTP()->ReleaseHTTPRequest( m_activeRequest[idx]->hOpenResource );
			m_activeRequest[idx]->error = HTTP_ERROR_API;
			m_activeRequest[idx]->status = HTTP_ERROR;
		}
	}
}

void DownloadManager::Update( void )
{
	CheckActiveDownload();
	// Inferred from the inlined queue check. Scout combines this test
	// with the first one inside StartNewDownload.
	if ( m_queuedRequests.Count() )
		StartNewDownload();
}

void DownloadManager::OnHTTPRequestCompleted( HTTPRequestCompleted_t *pCallback, bool bIOFailure )
{
	if ( !pCallback || bIOFailure )
		return;
	int idx = (int)pCallback->m_ulContextValue;
	if ( !m_activeRequest.IsValidIndex( idx ) )
		return;

	RequestContext *rc = m_activeRequest[idx];
	uint32 unBodySize;
	bool bFailed = !pCallback->m_bRequestSuccessful;
	if ( !bFailed && pCallback->m_eStatusCode != k_EHTTPStatusCode200OK && pCallback->m_eStatusCode != k_EHTTPStatusCode304NotModified )
		bFailed = true;
	if ( !bFailed && !SteamHTTP()->GetHTTPResponseBodySize( pCallback->m_hRequest, &unBodySize ) )
		bFailed = true;
	if ( !bFailed && !unBodySize )
		bFailed = true;
	if ( bFailed )
	{
		Con_DPrintf( "Failed HTTP download of %s%s.\n", rc->baseURL, rc->gamePath );
		m_activeRequest[idx]->error = HTTP_ERROR_API;
		m_activeRequest[idx]->status = HTTP_ERROR;
		return;
	}

	CUtlBuffer buf;
	buf.EnsureCapacity( unBodySize );
	buf.SeekPut( CUtlBuffer::SEEK_HEAD, unBodySize );
	SteamHTTP()->GetHTTPResponseBodyData( pCallback->m_hRequest, (uint8 *)buf.Base(), unBodySize );
	if ( !FS_FileExists( rc->gamePath ) )
	{
		char filedir[260];
		strncpy( filedir, rc->gamePath, sizeof( filedir ) );
		COM_FixSlashes( filedir );
		char *pszFileName = strrchr( filedir, '/' );
		if ( pszFileName )
		{
			*pszFileName = 0;
			FS_CreateDirHierarchy( filedir, "GAMEDOWNLOAD" );
		}
		else
			FS_CreateDirHierarchy( "", "GAMEDOWNLOAD" );

		FileHandle_t fp = FS_OpenPathID( rc->gamePath, "wb", "GAMEDOWNLOAD" );
		if ( fp )
		{
			FS_Write( buf.Base(), unBodySize, 1, fp );
			FS_Close( fp );
			Con_DPrintf( "Saved %s%s to disk\n", rc->baseURL, rc->gamePath );
		}
	}

	m_activeRequest[idx]->error = HTTP_ERROR_NONE;
	m_activeRequest[idx]->status = HTTP_DONE;
	SteamHTTP()->ReleaseHTTPRequest( pCallback->m_hRequest );
}


extern "C"
{
void CL_HTTPUpdate( void )
{
	TheDownloadManager.Update();
}

void CL_HTTPStop_f( void )
{
	TheDownloadManager.Stop();
}

void CL_HTTPCancel_f( void )
{
	TheDownloadManager.Stop();
	TheDownloadManager.ClearDownloads();
}

void CL_QueueHTTPDownload( const char *filename )
{
	TheDownloadManager.Queue( cl.downloadUrl, filename );
}

int CL_GetDownloadQueueSize( void )
{
	return TheDownloadManager.GetQueueSize();
}
}

static char *DL_SharedVarArgs( char *format, ... )
{
	va_list argptr;
	const int BufLen = 1024;
	const int NumBuffers = 4;
	static char string[NumBuffers][BufLen];
	static int curstring;
	curstring = ( curstring + 1 ) % NumBuffers;
	va_start( argptr, format );
	vsnprintf( string[curstring], BufLen, format, argptr );
	va_end( argptr );
	return string[curstring];
}


extern "C"
{
int CL_CanUseHTTPDownload( void )
{
	if ( cl.downloadUrl[0] )
	{
		const char *serverMapName = DL_SharedVarArgs( "%s:%s", cls.servername, cl.levelname );
		return !TheDownloadManager.HasMapBeenDownloadedFromServer( serverMapName );
	}
	return 0;
}

void CL_MarkMapAsUsingHTTPDownload( void )
{
	const char *serverMapName = DL_SharedVarArgs( "%s:%s", cls.servername, cl.levelname );
	TheDownloadManager.MarkMapAsDownloadedFromServer( serverMapName );
}
}
#endif // HW_ENGINE
