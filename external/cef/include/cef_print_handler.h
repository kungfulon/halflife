#ifndef CEF_INCLUDE_CEF_PRINT_HANDLER_H
#define CEF_INCLUDE_CEF_PRINT_HANDLER_H

#include "include/cef_base.h"

class CefPrintInfoTraits
{
public:
	typedef cef_print_info_t struct_type;
	static void init( struct_type *s ) {}
	static void clear( struct_type *s ) {}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		dst->scale = src->scale;
	}
};
class CefPrintOptionsTraits
{
public:
	typedef cef_print_options_t struct_type;
	static void init( struct_type *s ) {}
	static void clear( struct_type *s ) {}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		memcpy( dst, src, sizeof( struct_type ) );
	}
};
typedef CefStructBase<CefPrintInfoTraits> CefPrintInfo;
typedef CefStructBase<CefPrintOptionsTraits> CefPrintOptions;

class CefPrintHandler : public virtual CefBase
{
public:
	virtual bool GetPrintOptions( CefRefPtr<CefBrowser>, CefPrintOptions & ) = 0;
	virtual bool GetPrintHeaderFooter( CefRefPtr<CefBrowser>, CefRefPtr<CefFrame>, const CefPrintInfo &, const CefString &, const CefString &, int, int, CefString &, CefString &, CefString &, CefString &, CefString &, CefString & ) = 0;
};

#endif // CEF_INCLUDE_CEF_PRINT_HANDLER_H
