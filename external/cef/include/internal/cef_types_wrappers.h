#ifndef CEF_INCLUDE_INTERNAL_CEF_TYPES_WRAPPERS_H
#define CEF_INCLUDE_INTERNAL_CEF_TYPES_WRAPPERS_H

#include "include/internal/cef_types.h"

template <class traits>
class CefStructBase : public traits::struct_type
{
public:
	typedef typename traits::struct_type struct_type;
	CefStructBase() : attached_to_( NULL ) { Init(); }
	virtual ~CefStructBase()
	{
		if ( !attached_to_ )
			Clear( this );
	}

	CefStructBase( const CefStructBase &s ) { Init(); Set( s, true ); }
	CefStructBase( const struct_type &s ) { Init(); Set( s, true ); }
	void Reset()
	{
		if ( !attached_to_ )
			Clear( this );
		Init();
	}
	void AttachTo( struct_type &s )
	{
		if ( !attached_to_ )
			Clear( this );
		attached_to_ = &s;
		memcpy( static_cast<struct_type *>( this ), &s, sizeof( struct_type ) );
	}
	void DetachTo( struct_type &s )
	{
		if ( &s != attached_to_ )
			Clear( &s );
		memcpy( &s, static_cast<struct_type *>( this ), sizeof( struct_type ) );
		Init();
	}
	void Set( const struct_type &s, bool copy ) { traits::set( &s, this, copy ); }
	CefStructBase &operator=( const CefStructBase &s )
	{
		Set( s, true );
		return *this;
	}
	CefStructBase &operator=( const struct_type &s )
	{
		Set( s, true );
		return *this;
	}

private:
	void Init()
	{
		memset( static_cast<struct_type *>( this ), 0, sizeof( struct_type ) );
		attached_to_ = NULL;
		traits::init( this );
	}
	void Clear( struct_type *s ) { traits::clear( s ); }

	struct_type *attached_to_;
};

class CefRectTraits
{
public:
	typedef cef_rect_t struct_type;
	static void init( struct_type *s ) {}
	static void clear( struct_type *s )
	{
	}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		*dst = *src;
	}
};

class CefRect : public CefStructBase<CefRectTraits>
{
public:
	CefRect() {}
	CefRect( const CefRect &r ) : CefStructBase<CefRectTraits>( r ) {}
	CefRect( const cef_rect_t &r ) : CefStructBase<CefRectTraits>( r ) {}
	CefRect( int x, int y, int width, int height ) { Set( x, y, width, height ); }
	void Set( int x, int y, int width, int height )
	{
		this->x = x;
		this->y = y;
		this->width = width;
		this->height = height;
	}
	bool IsEmpty() const { return width <= 0 || height <= 0; }
};

class CefPopupFeaturesTraits
{
public:
	typedef cef_popup_features_t struct_type;
	static void init( struct_type *s )
	{
		s->menuBarVisible = true;
		s->statusBarVisible = true;
		s->toolBarVisible = true;
		s->locationBarVisible = true;
		s->scrollbarsVisible = true;
		s->resizable = true;
	}
	static void clear( struct_type *s )
	{
		if ( s->additionalFeatures )
			cef_string_list_free( s->additionalFeatures );
	}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		dst->additionalFeatures = src->additionalFeatures ? cef_string_list_copy( src->additionalFeatures ) : NULL;
		dst->x = src->x;
		dst->xSet = src->xSet;
		dst->y = src->y;
		dst->ySet = src->ySet;
		dst->width = src->width;
		dst->widthSet = src->widthSet;
		dst->height = src->height;
		dst->heightSet = src->heightSet;
		dst->menuBarVisible = src->menuBarVisible;
		dst->statusBarVisible = src->statusBarVisible;
		dst->toolBarVisible = src->toolBarVisible;
		dst->locationBarVisible = src->locationBarVisible;
		dst->scrollbarsVisible = src->scrollbarsVisible;
		dst->resizable = src->resizable;
		dst->fullscreen = src->fullscreen;
		dst->dialog = src->dialog;
	}
};
typedef CefStructBase<CefPopupFeaturesTraits> CefPopupFeatures;

class CefSettingsTraits
{
public:
	typedef cef_settings_t struct_type;
	static void init( struct_type *s ) { s->size = sizeof( struct_type ); }
	static void clear( struct_type *s )
	{
		cef_string_utf8_clear( &s->cache_path );
		cef_string_utf8_clear( &s->user_agent );
		cef_string_utf8_clear( &s->product_version );
		cef_string_utf8_clear( &s->locale );
		if ( s->extra_plugin_paths )
			cef_string_list_free( s->extra_plugin_paths );
		cef_string_utf8_clear( &s->log_file );
		cef_string_utf8_clear( &s->javascript_flags );
	}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		dst->size = src->size;
		dst->multi_threaded_message_loop = src->multi_threaded_message_loop;
		cef_string_utf8_set( src->cache_path.str, src->cache_path.length, &dst->cache_path, copy );
		cef_string_utf8_set( src->user_agent.str, src->user_agent.length, &dst->user_agent, copy );
		cef_string_utf8_set( src->product_version.str, src->product_version.length, &dst->product_version, copy );
		cef_string_utf8_set( src->locale.str, src->locale.length, &dst->locale, copy );
		dst->extra_plugin_paths = src->extra_plugin_paths && copy ? cef_string_list_copy( src->extra_plugin_paths ) : src->extra_plugin_paths;
		cef_string_utf8_set( src->log_file.str, src->log_file.length, &dst->log_file, copy );
		dst->log_severity = src->log_severity;
		dst->graphics_implementation = src->graphics_implementation;
		dst->local_storage_quota = src->local_storage_quota;
		dst->session_storage_quota = src->session_storage_quota;
		cef_string_utf8_set( src->javascript_flags.str, src->javascript_flags.length, &dst->javascript_flags, copy );
	}
};
typedef CefStructBase<CefSettingsTraits> CefSettings;

class CefBrowserSettingsTraits
{
public:
	typedef cef_browser_settings_t struct_type;
	static void init( struct_type *s ) { s->size = sizeof( struct_type ); }
	static void clear( struct_type *s )
	{
		cef_string_utf8_clear( &s->standard_font_family );
		cef_string_utf8_clear( &s->fixed_font_family );
		cef_string_utf8_clear( &s->serif_font_family );
		cef_string_utf8_clear( &s->sans_serif_font_family );
		cef_string_utf8_clear( &s->cursive_font_family );
		cef_string_utf8_clear( &s->fantasy_font_family );
		cef_string_utf8_clear( &s->default_encoding );
		cef_string_utf8_clear( &s->user_style_sheet_location );
	}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		dst->size = src->size;
		dst->drag_drop_disabled = src->drag_drop_disabled;
		dst->load_drops_disabled = src->load_drops_disabled;
		dst->history_disabled = src->history_disabled;
		cef_string_utf8_set( src->standard_font_family.str, src->standard_font_family.length, &dst->standard_font_family, copy );
		cef_string_utf8_set( src->fixed_font_family.str, src->fixed_font_family.length, &dst->fixed_font_family, copy );
		cef_string_utf8_set( src->serif_font_family.str, src->serif_font_family.length, &dst->serif_font_family, copy );
		cef_string_utf8_set( src->sans_serif_font_family.str, src->sans_serif_font_family.length, &dst->sans_serif_font_family, copy );
		cef_string_utf8_set( src->cursive_font_family.str, src->cursive_font_family.length, &dst->cursive_font_family, copy );
		cef_string_utf8_set( src->fantasy_font_family.str, src->fantasy_font_family.length, &dst->fantasy_font_family, copy );
		dst->default_font_size = src->default_font_size;
		dst->default_fixed_font_size = src->default_fixed_font_size;
		dst->minimum_font_size = src->minimum_font_size;
		dst->minimum_logical_font_size = src->minimum_logical_font_size;
		dst->remote_fonts_disabled = src->remote_fonts_disabled;
		cef_string_utf8_set( src->default_encoding.str, src->default_encoding.length, &dst->default_encoding, copy );
		dst->encoding_detector_enabled = src->encoding_detector_enabled;
		dst->javascript_disabled = src->javascript_disabled;
		dst->javascript_open_windows_disallowed = src->javascript_open_windows_disallowed;
		dst->javascript_close_windows_disallowed = src->javascript_close_windows_disallowed;
		dst->javascript_access_clipboard_disallowed = src->javascript_access_clipboard_disallowed;
		dst->dom_paste_disabled = src->dom_paste_disabled;
		dst->caret_browsing_enabled = src->caret_browsing_enabled;
		dst->java_disabled = src->java_disabled;
		dst->plugins_disabled = src->plugins_disabled;
		dst->universal_access_from_file_urls_allowed = src->universal_access_from_file_urls_allowed;
		dst->file_access_from_file_urls_allowed = src->file_access_from_file_urls_allowed;
		dst->web_security_disabled = src->web_security_disabled;
		dst->xss_auditor_enabled = src->xss_auditor_enabled;
		dst->image_load_disabled = src->image_load_disabled;
		dst->shrink_standalone_images_to_fit = src->shrink_standalone_images_to_fit;
		dst->site_specific_quirks_disabled = src->site_specific_quirks_disabled;
		dst->text_area_resize_disabled = src->text_area_resize_disabled;
		dst->page_cache_disabled = src->page_cache_disabled;
		dst->tab_to_links_disabled = src->tab_to_links_disabled;
		dst->hyperlink_auditing_disabled = src->hyperlink_auditing_disabled;
		dst->user_style_sheet_enabled = src->user_style_sheet_enabled;
		cef_string_utf8_set( src->user_style_sheet_location.str, src->user_style_sheet_location.length, &dst->user_style_sheet_location, copy );
		dst->author_and_user_styles_disabled = src->author_and_user_styles_disabled;
		dst->local_storage_disabled = src->local_storage_disabled;
		dst->databases_disabled = src->databases_disabled;
		dst->application_cache_disabled = src->application_cache_disabled;
		dst->webgl_disabled = src->webgl_disabled;
		dst->accelerated_compositing_enabled = src->accelerated_compositing_enabled;
		dst->threaded_compositing_enabled = src->threaded_compositing_enabled;
		dst->accelerated_layers_disabled = src->accelerated_layers_disabled;
		dst->accelerated_video_disabled = src->accelerated_video_disabled;
		dst->accelerated_2d_canvas_disabled = src->accelerated_2d_canvas_disabled;
		dst->accelerated_painting_disabled = src->accelerated_painting_disabled;
		dst->accelerated_filters_disabled = src->accelerated_filters_disabled;
		dst->accelerated_plugins_disabled = src->accelerated_plugins_disabled;
		dst->developer_tools_disabled = src->developer_tools_disabled;
		dst->fullscreen_enabled = src->fullscreen_enabled;
	}
};
typedef CefStructBase<CefBrowserSettingsTraits> CefBrowserSettings;

class CefCookieTraits
{
public:
	typedef cef_cookie_t struct_type;
	static void init( struct_type *s ) {}
	static void clear( struct_type *s )
	{
		cef_string_utf8_clear( &s->name );
		cef_string_utf8_clear( &s->value );
		cef_string_utf8_clear( &s->domain );
		cef_string_utf8_clear( &s->path );
	}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		cef_string_utf8_set( src->name.str, src->name.length, &dst->name, copy );
		cef_string_utf8_set( src->value.str, src->value.length, &dst->value, copy );
		cef_string_utf8_set( src->domain.str, src->domain.length, &dst->domain, copy );
		cef_string_utf8_set( src->path.str, src->path.length, &dst->path, copy );
		dst->secure = src->secure;
		dst->httponly = src->httponly;
		dst->creation = src->creation;
		dst->last_access = src->last_access;
		dst->has_expires = src->has_expires;
		dst->expires = src->expires;
	}
};
typedef CefStructBase<CefCookieTraits> CefCookie;


class CefMenuInfoTraits
{
public:
	typedef cef_menu_info_t struct_type;
	static void init( struct_type *s ) {}
	static void clear( struct_type *s )
	{
		cef_string_utf8_clear( &s->linkUrl );
		cef_string_utf8_clear( &s->imageUrl );
		cef_string_utf8_clear( &s->pageUrl );
		cef_string_utf8_clear( &s->frameUrl );
		cef_string_utf8_clear( &s->selectionText );
		cef_string_utf8_clear( &s->misspelledWord );
		cef_string_utf8_clear( &s->securityInfo );
	}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		dst->typeFlags = src->typeFlags;
		dst->x = src->x;
		dst->y = src->y;
		cef_string_utf8_set( src->linkUrl.str, src->linkUrl.length, &dst->linkUrl, copy );
		cef_string_utf8_set( src->imageUrl.str, src->imageUrl.length, &dst->imageUrl, copy );
		cef_string_utf8_set( src->pageUrl.str, src->pageUrl.length, &dst->pageUrl, copy );
		cef_string_utf8_set( src->frameUrl.str, src->frameUrl.length, &dst->frameUrl, copy );
		cef_string_utf8_set( src->selectionText.str, src->selectionText.length, &dst->selectionText, copy );
		cef_string_utf8_set( src->misspelledWord.str, src->misspelledWord.length, &dst->misspelledWord, copy );
		cef_string_utf8_set( src->securityInfo.str, src->securityInfo.length, &dst->securityInfo, copy );
		dst->editFlags = src->editFlags;
	}
};
typedef CefStructBase<CefMenuInfoTraits> CefMenuInfo;

class CefTimeTraits
{
public:
	typedef cef_time_t struct_type;
	static void init( struct_type *s ) {}
	static void clear( struct_type *s ) {}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		*dst = *src;
	}
};

class CefTime : public CefStructBase<CefTimeTraits>
{
public:
	CefTime() {}
	CefTime( const cef_time_t &value ) : CefStructBase<CefTimeTraits>( value ) {}
};

class CefURLPartsTraits
{
public:
	typedef cef_urlparts_t struct_type;
	static void init( struct_type *s ) {}
	static void clear( struct_type *s )
	{
		cef_string_utf8_clear( &s->spec );
		cef_string_utf8_clear( &s->scheme );
		cef_string_utf8_clear( &s->username );
		cef_string_utf8_clear( &s->password );
		cef_string_utf8_clear( &s->host );
		cef_string_utf8_clear( &s->port );
		cef_string_utf8_clear( &s->path );
		cef_string_utf8_clear( &s->query );
	}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		cef_string_utf8_set( src->spec.str, src->spec.length, &dst->spec, copy );
		cef_string_utf8_set( src->scheme.str, src->scheme.length, &dst->scheme, copy );
		cef_string_utf8_set( src->username.str, src->username.length, &dst->username, copy );
		cef_string_utf8_set( src->password.str, src->password.length, &dst->password, copy );
		cef_string_utf8_set( src->host.str, src->host.length, &dst->host, copy );
		cef_string_utf8_set( src->port.str, src->port.length, &dst->port, copy );
		cef_string_utf8_set( src->path.str, src->path.length, &dst->path, copy );
		cef_string_utf8_set( src->query.str, src->query.length, &dst->query, copy );
	}
};
typedef CefStructBase<CefURLPartsTraits> CefURLParts;

#endif // CEF_INCLUDE_INTERNAL_CEF_TYPES_WRAPPERS_H
