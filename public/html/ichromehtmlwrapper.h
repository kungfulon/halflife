#ifndef HTML_ICHROMEHTMLWRAPPER_H
#define HTML_ICHROMEHTMLWRAPPER_H
#ifdef _WIN32
#pragma once
#endif

#include "archtypes.h"
#include "html/htmlmessages.h"

class CUtlString;
class IHTMLResponses;
class IHTMLResponses_HL1;
class IHTMLSerializer;
class HTMLCommandBuffer_t;

class IHTMLChromeController
{
public:
	virtual ~IHTMLChromeController() {}
	virtual bool Init( const char * arg1, const char * arg2 ) = 0;
	virtual void Shutdown() = 0;
	virtual bool RunFrame() = 0;
	virtual void SetWebCookie( const char * arg1, const char * arg2, const char * arg3, const char * arg4, int arg5 ) = 0;
	virtual void GetWebCookiesForURL( CUtlString * arg1, const char * arg2, const char * arg3 ) = 0;
	virtual void SetClientBuildID( uint64 arg1 ) = 0;
	virtual bool BHasPendingMessages() = 0;
	virtual void CreateBrowser( IHTMLResponses * arg1, bool arg2, const char * arg3 ) = 0;
	virtual void RemoveBrowser( IHTMLResponses * arg1 ) = 0;
	virtual void WakeThread() = 0;
	virtual HTMLCommandBuffer_t * GetFreeCommandBuffer( EHTMLCommands arg1, int arg2 ) = 0;
	virtual void PushCommand( HTMLCommandBuffer_t * arg1 ) = 0;
	virtual void SetCefThreadTargetFrameRate( uint32 arg1 ) = 0;
	virtual IHTMLSerializer * CreateSerializer( IHTMLResponses_HL1 * arg1 ) = 0;
};

#endif // HTML_ICHROMEHTMLWRAPPER_H
