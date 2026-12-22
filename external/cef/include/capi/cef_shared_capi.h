#ifndef CEF_INCLUDE_CAPI_CEF_SHARED_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_SHARED_CAPI_H

#include "include/internal/cef_types.h"

extern "C"
{
int cef_build_revision();
int cef_initialize( const cef_settings_t *settings, struct _cef_app_t *application, const cef_string_t *cookiePath );
void cef_shutdown();
void cef_do_message_loop_work();
void cef_run_message_loop();
void cef_quit_message_loop();
int cef_visit_all_cookies( struct _cef_cookie_visitor_t *visitor );
int cef_visit_url_cookies( const cef_string_t *url, int includeHttpOnly, struct _cef_cookie_visitor_t *visitor );
int cef_set_cookie( const cef_string_t *url, const cef_cookie_t *cookie );
int cef_delete_cookies( const cef_string_t *url, const cef_string_t *cookieName );
int cef_set_cookie_path( const cef_string_t *path );
int cef_add_cross_origin_whitelist_entry( const cef_string_t *sourceOrigin, const cef_string_t *targetProtocol, const cef_string_t *targetDomain, int allowTargetSubdomains );
int cef_remove_cross_origin_whitelist_entry( const cef_string_t *sourceOrigin, const cef_string_t *targetProtocol, const cef_string_t *targetDomain, int allowTargetSubdomains );
int cef_clear_cross_origin_whitelist();
int cef_register_custom_scheme( const cef_string_t *schemeName, int standard, int local, int displayIsolated );
int cef_register_scheme_handler_factory( const cef_string_t *schemeName, const cef_string_t *domainName, struct _cef_scheme_handler_factory_t *factory );
int cef_clear_scheme_handler_factories();
int cef_visit_storage( cef_storage_type_t type, const cef_string_t *origin, const cef_string_t *key, struct _cef_storage_visitor_t *visitor );
int cef_set_storage( cef_storage_type_t type, const cef_string_t *origin, const cef_string_t *key, const cef_string_t *value );
int cef_delete_storage( cef_storage_type_t type, const cef_string_t *origin, const cef_string_t *key );
int cef_set_storage_path( cef_storage_type_t type, const cef_string_t *path );
int cef_currently_on( cef_thread_id_t threadId );
int cef_post_task( cef_thread_id_t threadId, struct _cef_task_t *task );
int cef_post_delayed_task( cef_thread_id_t threadId, struct _cef_task_t *task, int64 delayMs );
int cef_parse_url( const cef_string_t *url, cef_urlparts_t *parts );
int cef_create_url( const cef_urlparts_t *parts, cef_string_t *url );
int cef_register_extension( const cef_string_t *extensionName, const cef_string_t *javascriptCode, struct _cef_v8handler_t *handler );
}

#endif // CEF_INCLUDE_CAPI_CEF_SHARED_CAPI_H
