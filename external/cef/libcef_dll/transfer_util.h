#ifndef CEF_LIBCEF_DLL_TRANSFER_UTIL_H
#define CEF_LIBCEF_DLL_TRANSFER_UTIL_H

#include "include/cef_base.h"

void transfer_string_list_contents( const std::vector<CefString> &source, cef_string_list_t dest );
void transfer_string_list_contents( cef_string_list_t source, std::vector<CefString> &dest );

void transfer_string_map_contents( const std::map<CefString, CefString> &source, cef_string_map_t dest );
void transfer_string_map_contents( cef_string_map_t source, std::map<CefString, CefString> &dest );

void transfer_string_multimap_contents( const std::multimap<CefString, CefString> &source, cef_string_multimap_t dest );
void transfer_string_multimap_contents( cef_string_multimap_t source, std::multimap<CefString, CefString> &dest );

#endif // CEF_LIBCEF_DLL_TRANSFER_UTIL_H
