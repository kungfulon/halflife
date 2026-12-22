#ifndef CEF_INCLUDE_INTERNAL_CEF_TYPES_H
#define CEF_INCLUDE_INTERNAL_CEF_TYPES_H

#include "include/internal/cef_string.h"
#include "include/internal/cef_string_list.h"
#include "include/internal/cef_string_map.h"

#include "include/internal/cef_string_multimap.h"

#include "include/internal/cef_time.h"
#include "include/internal/cef_types_linux.h"

typedef long long int int64;

typedef long long unsigned int uint64;

enum cef_log_severity_t
{
	LOGSEVERITY_VERBOSE = -1,
	LOGSEVERITY_INFO = 0,
	LOGSEVERITY_WARNING = 1,
	LOGSEVERITY_ERROR = 2,
	LOGSEVERITY_ERROR_REPORT = 3,
	LOGSEVERITY_DISABLE = 99
};

struct _cef_settings_t
{
	size_t size;
	bool multi_threaded_message_loop;
	cef_string_t cache_path;
	cef_string_t user_agent;
	cef_string_t product_version;
	cef_string_t locale;
	cef_string_list_t extra_plugin_paths;
	cef_string_t log_file;
	cef_log_severity_t log_severity;
	cef_graphics_implementation_t graphics_implementation;
	unsigned int local_storage_quota;
	unsigned int session_storage_quota;
	cef_string_t javascript_flags;
};

typedef _cef_settings_t cef_settings_t;

struct _cef_browser_settings_t
{
	size_t size;
	bool drag_drop_disabled;
	bool load_drops_disabled;
	bool history_disabled;
	cef_string_t standard_font_family;
	cef_string_t fixed_font_family;
	cef_string_t serif_font_family;
	cef_string_t sans_serif_font_family;
	cef_string_t cursive_font_family;
	cef_string_t fantasy_font_family;
	int default_font_size;
	int default_fixed_font_size;
	int minimum_font_size;
	int minimum_logical_font_size;
	bool remote_fonts_disabled;
	cef_string_t default_encoding;
	bool encoding_detector_enabled;
	bool javascript_disabled;
	bool javascript_open_windows_disallowed;
	bool javascript_close_windows_disallowed;
	bool javascript_access_clipboard_disallowed;
	bool dom_paste_disabled;
	bool caret_browsing_enabled;
	bool java_disabled;
	bool plugins_disabled;
	bool universal_access_from_file_urls_allowed;
	bool file_access_from_file_urls_allowed;
	bool web_security_disabled;
	bool xss_auditor_enabled;
	bool image_load_disabled;
	bool shrink_standalone_images_to_fit;
	bool site_specific_quirks_disabled;
	bool text_area_resize_disabled;
	bool page_cache_disabled;
	bool tab_to_links_disabled;
	bool hyperlink_auditing_disabled;
	bool user_style_sheet_enabled;
	cef_string_t user_style_sheet_location;
	bool author_and_user_styles_disabled;
	bool local_storage_disabled;
	bool databases_disabled;
	bool application_cache_disabled;
	bool webgl_disabled;
	bool accelerated_compositing_enabled;
	bool threaded_compositing_enabled;
	bool accelerated_layers_disabled;
	bool accelerated_video_disabled;
	bool accelerated_2d_canvas_disabled;
	bool accelerated_painting_disabled;
	bool accelerated_filters_disabled;
	bool accelerated_plugins_disabled;
	bool developer_tools_disabled;
	bool fullscreen_enabled;
};

typedef _cef_browser_settings_t cef_browser_settings_t;

struct _cef_cookie_t
{
	cef_string_t name;
	cef_string_t value;
	cef_string_t domain;
	cef_string_t path;
	bool secure;
	bool httponly;
	cef_time_t creation;
	cef_time_t last_access;
	bool has_expires;
	cef_time_t expires;
};

typedef _cef_cookie_t cef_cookie_t;

enum cef_mouse_button_type_t
{
	MBT_LEFT = 0,
	MBT_MIDDLE = 1,
	MBT_RIGHT = 2
};

enum cef_key_type_t
{
	KT_KEYUP = 0,
	KT_KEYDOWN = 1,
	KT_CHAR = 2
};

enum cef_handler_navtype_t
{
	NAVTYPE_LINKCLICKED = 0,
	NAVTYPE_FORMSUBMITTED = 1,
	NAVTYPE_BACKFORWARD = 2,
	NAVTYPE_RELOAD = 3,
	NAVTYPE_FORMRESUBMITTED = 4,
	NAVTYPE_OTHER = 5,
	NAVTYPE_LINKDROPPED = 6
};

enum cef_handler_errorcode_t
{
	ERR_FAILED = -2,
	ERR_ABORTED = -3,
	ERR_INVALID_ARGUMENT = -4,
	ERR_INVALID_HANDLE = -5,
	ERR_FILE_NOT_FOUND = -6,
	ERR_TIMED_OUT = -7,
	ERR_FILE_TOO_BIG = -8,
	ERR_UNEXPECTED = -9,
	ERR_ACCESS_DENIED = -10,
	ERR_NOT_IMPLEMENTED = -11,
	ERR_CONNECTION_CLOSED = -100,
	ERR_CONNECTION_RESET = -101,
	ERR_CONNECTION_REFUSED = -102,
	ERR_CONNECTION_ABORTED = -103,
	ERR_CONNECTION_FAILED = -104,
	ERR_NAME_NOT_RESOLVED = -105,
	ERR_INTERNET_DISCONNECTED = -106,
	ERR_SSL_PROTOCOL_ERROR = -107,
	ERR_ADDRESS_INVALID = -108,
	ERR_ADDRESS_UNREACHABLE = -109,
	ERR_SSL_CLIENT_AUTH_CERT_NEEDED = -110,
	ERR_TUNNEL_CONNECTION_FAILED = -111,
	ERR_NO_SSL_VERSIONS_ENABLED = -112,
	ERR_SSL_VERSION_OR_CIPHER_MISMATCH = -113,
	ERR_SSL_RENEGOTIATION_REQUESTED = -114,
	ERR_CERT_COMMON_NAME_INVALID = -200,
	ERR_CERT_DATE_INVALID = -201,
	ERR_CERT_AUTHORITY_INVALID = -202,
	ERR_CERT_CONTAINS_ERRORS = -203,
	ERR_CERT_NO_REVOCATION_MECHANISM = -204,
	ERR_CERT_UNABLE_TO_CHECK_REVOCATION = -205,
	ERR_CERT_REVOKED = -206,
	ERR_CERT_INVALID = -207,
	ERR_CERT_END = -208,
	ERR_INVALID_URL = -300,
	ERR_DISALLOWED_URL_SCHEME = -301,
	ERR_UNKNOWN_URL_SCHEME = -302,
	ERR_TOO_MANY_REDIRECTS = -310,
	ERR_UNSAFE_REDIRECT = -311,
	ERR_UNSAFE_PORT = -312,
	ERR_INVALID_RESPONSE = -320,
	ERR_INVALID_CHUNKED_ENCODING = -321,
	ERR_METHOD_NOT_SUPPORTED = -322,
	ERR_UNEXPECTED_PROXY_AUTH = -323,
	ERR_EMPTY_RESPONSE = -324,
	ERR_RESPONSE_HEADERS_TOO_BIG = -325,
	ERR_EMPTY_PROXY_LIST = -336,
	ERR_CONNECTION_TIMED_OUT = -118,
	ERR_CACHE_MISS = -400,
	ERR_INSECURE_RESPONSE = -501
};

enum cef_handler_cursortype_t
{
	TypePointer = 0,
	TypeCross = 1,
	TypeHand = 2,
	TypeIBeam = 3,
	TypeWait = 4,
	TypeHelp = 5,
	TypeEastResize = 6,
	TypeNorthResize = 7,
	TypeNorthEastResize = 8,
	TypeNorthWestResize = 9,
	TypeSouthResize = 10,
	TypeSouthEastResize = 11,
	TypeSouthWestResize = 12,
	TypeWestResize = 13,
	TypeNorthSouthResize = 14,
	TypeEastWestResize = 15,
	TypeNorthEastSouthWestResize = 16,
	TypeNorthWestSouthEastResize = 17,
	TypeColumnResize = 18,
	TypeRowResize = 19,
	TypeMiddlePanning = 20,
	TypeEastPanning = 21,
	TypeNorthPanning = 22,
	TypeNorthEastPanning = 23,
	TypeNorthWestPanning = 24,
	TypeSouthPanning = 25,
	TypeSouthEastPanning = 26,
	TypeSouthWestPanning = 27,
	TypeWestPanning = 28,
	TypeMove = 29,
	TypeVerticalText = 30,
	TypeCell = 31,
	TypeContextMenu = 32,
	TypeAlias = 33,
	TypeProgress = 34,
	TypeNoDrop = 35,
	TypeCopy = 36,
	TypeNone = 37,
	TypeNotAllowed = 38,
	TypeZoomIn = 39,
	TypeZoomOut = 40,
	TypeCustom = 41
};

enum cef_menu_id_t
{
	MENU_ID_NAV_BACK = 10,
	MENU_ID_NAV_FORWARD = 11,
	MENU_ID_NAV_RELOAD = 12,
	MENU_ID_NAV_RELOAD_NOCACHE = 13,
	MENU_ID_NAV_STOP = 14,
	MENU_ID_UNDO = 20,
	MENU_ID_REDO = 21,
	MENU_ID_CUT = 22,
	MENU_ID_COPY = 23,
	MENU_ID_PASTE = 24,
	MENU_ID_DELETE = 25,
	MENU_ID_SELECTALL = 26,
	MENU_ID_PRINT = 30,
	MENU_ID_VIEWSOURCE = 31
};

enum cef_paint_element_type_t
{
	PET_VIEW = 0,
	PET_POPUP = 1
};

enum cef_weburlrequest_flags_t {};

enum cef_postdataelement_type_t
{
	PDE_TYPE_EMPTY = 0,
	PDE_TYPE_BYTES = 1,
	PDE_TYPE_FILE = 2
};

enum cef_handler_focus_source_t
{
	FOCUS_SOURCE_NAVIGATION = 0,
	FOCUS_SOURCE_SYSTEM = 1,
	FOCUS_SOURCE_WIDGET = 2
};

struct _cef_rect_t
{
	int x;
	int y;
	int width;
	int height;
};

typedef _cef_rect_t cef_rect_t;

enum cef_thread_id_t
{
	TID_UI = 0,
	TID_IO = 1,
	TID_FILE = 2
};

enum cef_handler_statustype_t
{
	STATUSTYPE_TEXT = 0,
	STATUSTYPE_MOUSEOVER_URL = 1,
	STATUSTYPE_KEYBOARD_FOCUS_URL = 2
};

struct _cef_popup_features_t
{
	int x;
	bool xSet;
	int y;
	bool ySet;
	int width;
	bool widthSet;
	int height;
	bool heightSet;
	bool menuBarVisible;
	bool statusBarVisible;
	bool toolBarVisible;
	bool locationBarVisible;
	bool scrollbarsVisible;
	bool resizable;
	bool fullscreen;
	bool dialog;
	cef_string_list_t additionalFeatures;
};

typedef _cef_popup_features_t cef_popup_features_t;

enum cef_v8_propertyattribute_t {};
enum cef_v8_accesscontrol_t {};
enum cef_handler_keyevent_type_t {};
enum cef_drag_operations_mask_t {};
enum cef_storage_type_t {};

struct _cef_urlparts_t
{
	cef_string_t spec;
	cef_string_t scheme;
	cef_string_t username;
	cef_string_t password;
	cef_string_t host;
	cef_string_t port;
	cef_string_t path;
	cef_string_t query;
};
typedef _cef_urlparts_t cef_urlparts_t;

struct _cef_menu_info_t
{
	int typeFlags;
	int x;
	int y;
	cef_string_t linkUrl;
	cef_string_t imageUrl;
	cef_string_t pageUrl;
	cef_string_t frameUrl;
	cef_string_t selectionText;
	cef_string_t misspelledWord;
	int editFlags;
	cef_string_t securityInfo;
};
typedef _cef_menu_info_t cef_menu_info_t;

struct _cef_proxy_info_t
{
	int proxyType;
	cef_string_t proxyList;
};
typedef _cef_proxy_info_t cef_proxy_info_t;

struct _cef_print_info_t
{
	double scale;
};
typedef _cef_print_info_t cef_print_info_t;

// The Linux bridge copies the complete options record without inspecting it.
struct _cef_print_options_t
{
	unsigned int fields[18];
};
typedef _cef_print_options_t cef_print_options_t;

#endif // CEF_INCLUDE_INTERNAL_CEF_TYPES_H
