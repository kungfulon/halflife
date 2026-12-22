#ifndef CEF_INCLUDE_CEF_DOM_H
#define CEF_INCLUDE_CEF_DOM_H

#include "include/cef_base.h"

class CefDOMVisitor : public virtual CefBase
{
public:
	virtual void Visit( CefRefPtr<CefDOMDocument> ) = 0;
};


class CefDOMNode : public virtual CefBase
{
public:
	virtual int GetType() = 0;
	virtual bool IsText() = 0;
	virtual bool IsElement() = 0;
	virtual bool IsFormControlElement() = 0;
	virtual CefString GetFormControlElementType() = 0;
	virtual bool IsSame( CefRefPtr<CefDOMNode> ) = 0;
	virtual CefString GetName() = 0;
	virtual CefString GetValue() = 0;
	virtual bool SetValue( const CefString & ) = 0;
	virtual CefString GetAsMarkup() = 0;
	virtual CefRefPtr<CefDOMDocument> GetDocument() = 0;
	virtual CefRefPtr<CefDOMNode> GetParent() = 0;
	virtual CefRefPtr<CefDOMNode> GetPreviousSibling() = 0;
	virtual CefRefPtr<CefDOMNode> GetNextSibling() = 0;
	virtual bool HasChildren() = 0;
	virtual CefRefPtr<CefDOMNode> GetFirstChild() = 0;
	virtual CefRefPtr<CefDOMNode> GetLastChild() = 0;
	virtual void AddEventListener( const CefString &, CefRefPtr<CefDOMEventListener>, bool ) = 0;
	virtual CefString GetElementTagName() = 0;
	virtual bool HasElementAttributes() = 0;
	virtual bool HasElementAttribute( const CefString & ) = 0;
	virtual CefString GetElementAttribute( const CefString & ) = 0;
	virtual void GetElementAttributes( std::map<CefString, CefString> & ) = 0;
	virtual bool SetElementAttribute( const CefString &, const CefString & ) = 0;
	virtual CefString GetElementInnerText() = 0;
};

class CefDOMEvent : public virtual CefBase
{
public:
	virtual CefString GetType() = 0;
	virtual int GetCategory() = 0;
	virtual int GetPhase() = 0;
	virtual bool CanBubble() = 0;
	virtual bool CanCancel() = 0;
	virtual CefRefPtr<CefDOMDocument> GetDocument() = 0;
	virtual CefRefPtr<CefDOMNode> GetTarget() = 0;
	virtual CefRefPtr<CefDOMNode> GetCurrentTarget() = 0;
};

class CefDOMDocument : public virtual CefBase
{
public:
	virtual int GetType() = 0;
	virtual CefRefPtr<CefDOMNode> GetDocument() = 0;
	virtual CefRefPtr<CefDOMNode> GetBody() = 0;
	virtual CefRefPtr<CefDOMNode> GetHead() = 0;
	virtual CefString GetTitle() = 0;
	virtual CefRefPtr<CefDOMNode> GetElementById( const CefString & ) = 0;
	virtual CefRefPtr<CefDOMNode> GetFocusedNode() = 0;
	virtual bool HasSelection() = 0;
	virtual CefRefPtr<CefDOMNode> GetSelectionStartNode() = 0;
	virtual int GetSelectionStartOffset() = 0;
	virtual CefRefPtr<CefDOMNode> GetSelectionEndNode() = 0;
	virtual int GetSelectionEndOffset() = 0;
	virtual CefString GetSelectionAsMarkup() = 0;
	virtual CefString GetSelectionAsText() = 0;
	virtual CefString GetBaseURL() = 0;
	virtual CefString GetCompleteURL( const CefString & ) = 0;
};

class CefDOMEventListener : public virtual CefBase
{
public:
	virtual void HandleEvent( CefRefPtr<CefDOMEvent> ) = 0;
};

#endif // CEF_INCLUDE_CEF_DOM_H
