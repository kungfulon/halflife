#ifndef CEF_INCLUDE_CEF_DOWNLOAD_HANDLER_H
#define CEF_INCLUDE_CEF_DOWNLOAD_HANDLER_H

#include "include/cef_base.h"

class CefDownloadHandler : public virtual CefBase
{
public:
	virtual bool ReceivedData( void *, int ) = 0;
	virtual void Complete() = 0;
};

#endif // CEF_INCLUDE_CEF_DOWNLOAD_HANDLER_H
