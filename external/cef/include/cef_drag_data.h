#ifndef CEF_INCLUDE_CEF_DRAG_DATA_H
#define CEF_INCLUDE_CEF_DRAG_DATA_H

#include "include/cef_base.h"

class CefDragData : public virtual CefBase
{
public:
	virtual bool IsLink() = 0;
	virtual bool IsFragment() = 0;
	virtual bool IsFile() = 0;
	virtual CefString GetLinkURL() = 0;
	virtual CefString GetLinkTitle() = 0;
	virtual CefString GetLinkMetadata() = 0;
	virtual CefString GetFragmentText() = 0;
	virtual CefString GetFragmentHtml() = 0;
	virtual CefString GetFragmentBaseURL() = 0;
	virtual CefString GetFileExtension() = 0;
	virtual CefString GetFileName() = 0;
	virtual bool GetFileNames( std::vector<CefString> & ) = 0;
};

#endif // CEF_INCLUDE_CEF_DRAG_DATA_H
